// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_controller.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "base/auto_reset.h"
#include "base/functional/bind.h"
#include "base/location.h"
#include "base/task/sequenced_task_runner.h"
#include "base/time/time.h"
#include "base/uuid.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_common_utils.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/tab_group_sync/tab_group_sync_service_factory.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_tabrestore.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/saved_tab_groups/saved_tab_group_utils.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_user_gesture_details.h"
#include "components/saved_tab_groups/public/saved_tab_group.h"
#include "components/saved_tab_groups/public/tab_group_sync_service.h"
#include "components/saved_tab_groups/public/types.h"
#include "components/sessions/content/content_serialized_navigation_builder.h"
#include "components/sessions/content/session_tab_helper.h"
#include "components/sessions/core/serialized_user_agent_override.h"
#include "components/sessions/core/session_constants.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/tabs/public/tab_group.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "lithium/browser/ui/workspaces/workspace_restore.h"
#include "lithium/browser/ui/workspaces/workspace_service_factory.h"
#include "lithium/browser/ui/workspaces/workspace_snapshot.h"
#include "lithium/browser/ui/workspaces/workspace_tab_state.h"
#include "ui/base/base_window.h"
#include "ui/gfx/range/range.h"
#include "url/gurl.h"

namespace lithium {

namespace {

// The delay of session restore.
constexpr base::TimeDelta kSaveDelay = base::Milliseconds(2500);

TabStripUserGestureDetails GestureDetails() {
  return TabStripUserGestureDetails(
      TabStripUserGestureDetails::GestureType::kOther);
}

int GetEntryId(tabs::TabInterface* tab) {
  content::NavigationEntry* const entry =
      tab->GetContents()->GetController().GetLastCommittedEntry();
  return entry ? entry->GetUniqueID() : 0;
}

// Fills in the history of a tab the way session restore keeps it.
void AddNavigations(content::WebContents* contents,
                    WorkspaceSnapshot::Tab& tab) {
  content::NavigationController& controller = contents->GetController();
  const int current = controller.GetCurrentEntryIndex();
  const int pending = controller.GetPendingEntryIndex();
  const int first = std::max(current - sessions::gMaxPersistNavigationCount, 0);
  const int end = std::min(current + sessions::gMaxPersistNavigationCount,
                           controller.GetEntryCount());
  for (int i = first; i < end; ++i) {
    content::NavigationEntry* const entry = i == pending
                                                ? controller.GetPendingEntry()
                                                : controller.GetEntryAtIndex(i);
    if (!entry || entry->IsInitialEntry() ||
        !ShouldTrackURLForRestore(entry->GetVirtualURL())) {
      continue;
    }
    tab.navigations.push_back(
        sessions::ContentSerializedNavigationBuilder::FromNavigationEntry(
            i, entry));
    if (i <= current) {
      tab.selected_navigation = static_cast<int>(tab.navigations.size()) - 1;
    }
  }
}

}  // namespace

DEFINE_USER_DATA(WorkspaceController);

WorkspaceController::TabRecord::TabRecord() = default;
WorkspaceController::TabRecord::TabRecord(TabRecord&&) = default;
WorkspaceController::TabRecord& WorkspaceController::TabRecord::operator=(
    TabRecord&&) = default;
WorkspaceController::TabRecord::~TabRecord() = default;

// static
std::unique_ptr<WorkspaceController> WorkspaceController::MaybeCreate(
    BrowserWindowInterface* browser) {
  if (browser->GetType() != BrowserWindowInterface::TYPE_NORMAL) {
    return nullptr;
  }
  WorkspaceService* const service =
      WorkspaceServiceFactory::GetForProfile(browser->GetProfile());
  return service ? std::make_unique<WorkspaceController>(browser, service)
                 : nullptr;
}

WorkspaceController::WorkspaceController(BrowserWindowInterface* browser,
                                         WorkspaceService* service)
    : browser_(browser),
      service_(service),
      scoped_data_(browser->GetUnownedUserDataHost(), *this) {
  service_->AddController(this);
  service_observation_.Observe(service_);
}

WorkspaceController::~WorkspaceController() {
  service_->RemoveController(this);
}

// static
WorkspaceController* WorkspaceController::From(
    BrowserWindowInterface* browser) {
  return browser ? Get(browser->GetUnownedUserDataHost()) : nullptr;
}

void WorkspaceController::StartObserving() {
  tab_strip()->AddObserver(this);
  for (tabs::TabInterface* tab : *tab_strip()) {
    AddTab(tab);
  }
  Update();
}

bool WorkspaceController::HasWorkspace(const std::string& id) const {
  return !closing_ && std::ranges::any_of(tabs_, [&id](const auto& it) {
    return it.second.state->workspace_id() == id;
  });
}

int WorkspaceController::GetTabCount(const std::string& id) const {
  const WorkspaceController* const controller =
      id.empty() ? this : service_->FindController(id);
  if (!controller) {
    return service_->GetSavedTabCount(id);
  }
  return std::ranges::count_if(controller->tabs_, [&id](const auto& it) {
    return it.second.state->workspace_id() == id;
  });
}

void WorkspaceController::SwitchTo(const std::string& id) {
  if (closing_ || id == shown_workspace_) {
    return;
  }
  if (tabs::TabInterface* const tab = FindTabToShow(id)) {
    Activate(tab);
    return;
  }
  if (id.empty()) {
    OpenNewTab(id);
    return;
  }
  if (!service_->GetWorkspace(id)) {
    return;
  }
  if (WorkspaceController* const other = service_->FindController(id)) {
    other->SwitchTo(id);
    other->browser_->GetWindow()->Activate();
    return;
  }
  if (service_->GetSavedTabCount(id) == 0) {
    OpenNewTab(id);
    return;
  }
  service_->LoadTabs(id, base::BindOnce(&WorkspaceController::OnTabsLoaded,
                                        weak_factory_.GetWeakPtr(), id));
}

void WorkspaceController::MoveTabs(const std::vector<tabs::TabHandle>& tabs,
                                   const std::string& id) {
  if (closing_ || (!id.empty() && !service_->GetWorkspace(id))) {
    return;
  }
  if (!id.empty() && !HasWorkspace(id)) {
    if (WorkspaceController* const other = service_->FindController(id)) {
      MoveTabsToWindow(tabs, *other, id);
      return;
    }
    if (service_->GetSavedTabCount(id) > 0) {
      // Open its tabs first, so that the moved ones join them.
      service_->LoadTabs(
          id, base::BindOnce(&WorkspaceController::OnTabsLoadedForMove,
                             weak_factory_.GetWeakPtr(), tabs, id));
      return;
    }
  }
  MoveTabsWithinWindow(tabs, id);
}

void WorkspaceController::DeleteWorkspace(const std::string& id) {
  if (id.empty() || closing_) {
    return;
  }
  if (WorkspaceController* const other = service_->FindController(id);
      other && other != this) {
    other->DeleteWorkspace(id);
    return;
  }

  if (shown_workspace_ == id) {
    SwitchTo(std::string());
  }
  std::vector<content::WebContents*> contents;
  for (tabs::TabInterface* tab : *tab_strip()) {
    if (GetWorkspaceId(tab) == id) {
      contents.push_back(tab->GetContents());
    }
  }
  for (content::WebContents* it : contents) {
    const int index = tab_strip()->GetIndexOfWebContents(it);
    if (index != TabStripModel::kNoTab) {
      tab_strip()->CloseWebContentsAt(index, CLOSE_CREATE_HISTORICAL_TAB);
    }
  }
  // Tabs that ask before they close are still there. They move to the main
  // workspace, see OnWorkspacesChanged().
  service_->Delete(id);
}

void WorkspaceController::SetWorkspaceOfRestoredGroup(
    const tab_groups::TabGroupId& group,
    const std::map<std::string, std::string>& extra_data) {
  const auto it = extra_data.find(kWorkspaceExtraDataKey);
  const std::string id = ChooseWorkspaceOfRestoredTab(
      it == extra_data.end() ? std::string() : it->second,
      /*with_window=*/true);
  for (tabs::TabInterface* tab : *tab_strip()) {
    if (tab->GetGroup() == group) {
      SetWorkspace(tab, id);
    }
  }
  Update();
}

base::CallbackListSubscription WorkspaceController::RegisterChangedCallback(
    base::RepeatingClosure callback) {
  return changed_callbacks_.Add(std::move(callback));
}

void WorkspaceController::OnTabStripModelChanged(
    TabStripModel* tab_strip_model,
    const TabStripModelChange& change,
    const TabStripSelectionChange& selection) {
  switch (change.type()) {
    case TabStripModelChange::kInserted:
      for (const auto& it : change.GetInsert()->contents) {
        AddTab(it.tab);
      }
      break;
    case TabStripModelChange::kRemoved:
      for (const auto& it : change.GetRemove()->contents) {
        ScheduleSave(GetWorkspaceId(it.tab));
        tabs_.erase(it.tab);
      }
      break;
    case TabStripModelChange::kMoved:
      ScheduleSave(GetWorkspaceId(change.GetMove()->tab));
      break;
    case TabStripModelChange::kReplaced:
    case TabStripModelChange::kSelectionOnly:
      break;
  }
  if (selection.active_tab_changed()) {
    ScheduleSave(GetWorkspaceId(selection.new_tab));
  }
  Update();
}

void WorkspaceController::OnTabChangedAt(tabs::TabInterface* tab,
                                         TabChangeType change_type) {
  const auto it = tabs_.find(tab);
  if (it == tabs_.end()) {
    return;
  }
  const int entry_id = GetEntryId(tab);
  if (it->second.entry_id != entry_id) {
    it->second.entry_id = entry_id;
    ScheduleSave(it->second.state->workspace_id());
  }
}

void WorkspaceController::OnTabPinnedStateChanged(tabs::TabInterface* tab,
                                                  int index) {
  ScheduleSave(GetWorkspaceId(tab));
}

void WorkspaceController::TabGroupedStateChanged(
    TabStripModel* tab_strip_model,
    std::optional<tab_groups::TabGroupId> old_group,
    std::optional<tab_groups::TabGroupId> new_group,
    tabs::TabInterface* tab,
    int index) {
  if (new_group) {
    // A group is in one workspace, and a tab that joins it follows. Several
    // tabs may join at once, so look for one that was there before.
    for (tabs::TabInterface* other : *tab_strip_model) {
      if (other != tab && other->GetGroup() == new_group &&
          tabs_.contains(other) && !AreInSameWorkspace(tab, other)) {
        SetWorkspace(tab, GetWorkspaceId(other));
        break;
      }
    }
  }
  ScheduleSave(GetWorkspaceId(tab));
  Update();
}

void WorkspaceController::OnTabGroupChanged(const TabGroupChange& change) {
  if (change.type != TabGroupChange::kVisualsChanged) {
    return;
  }
  for (tabs::TabInterface* tab : *tab_strip()) {
    if (tab->GetGroup() == change.group) {
      ScheduleSave(GetWorkspaceId(tab));
      return;
    }
  }
}

void WorkspaceController::OnSplitTabChanged(const SplitTabChange& change) {
  const split_tabs::SplitTabData* const split =
      change.type == SplitTabChange::Type::kAdded ||
              change.type == SplitTabChange::Type::kContentsChanged
          ? tab_strip()->GetSplitData(change.split_id)
          : nullptr;
  if (!split) {
    return;
  }
  // The tabs of a split view are seen together, so they share a workspace.
  const std::vector<tabs::TabInterface*> tabs = split->ListTabs();
  const auto shown = std::ranges::find_if_not(tabs, &IsTabHidden);
  if (shown == tabs.end()) {
    return;
  }
  const std::string id = GetWorkspaceId(*shown);
  for (tabs::TabInterface* tab : tabs) {
    SetWorkspace(tab, id);
  }
  Update();
}

void WorkspaceController::WillCloseAllTabs(TabStripModel* tab_strip_model) {
  if (closing_) {
    return;
  }
  save_timer_.Stop();
  for (const auto& [tab, record] : tabs_) {
    if (!record.state->workspace_id().empty()) {
      changed_workspaces_.insert(record.state->workspace_id());
    }
  }
  SaveChangedWorkspaces();
  closing_ = true;
}

void WorkspaceController::CloseAllTabsStopped(TabStripModel* tab_strip_model,
                                              CloseAllStoppedReason reason) {
  if (reason == kCloseAllCanceled) {
    closing_ = false;
  }
}

void WorkspaceController::OnTabStripModelDestroyed(
    TabStripModel* tab_strip_model) {
  closing_ = true;
  save_timer_.Stop();
  tabs_.clear();
}

void WorkspaceController::OnWorkspacesChanged() {
  for (const auto& [tab, record] : tabs_) {
    const std::string& id = record.state->workspace_id();
    if (!id.empty() && !service_->GetWorkspace(id)) {
      SetWorkspace(tab, std::string());
    }
  }
  Update();
  changed_callbacks_.Notify();
}

TabStripModel* WorkspaceController::tab_strip() const {
  return browser_->GetTabStripModel();
}

void WorkspaceController::AddTab(tabs::TabInterface* tab) {
  std::string id = ChooseWorkspace(tab);
  TabRecord record;
  record.entry_id = GetEntryId(tab);
  record.state = std::make_unique<WorkspaceTabState>(*tab, std::string());
  tabs_.insert_or_assign(tab, std::move(record));
  SetWorkspace(tab, id);
}

std::string WorkspaceController::ChooseWorkspace(tabs::TabInterface* tab) {
  std::optional<std::string> restored;
  if (const RestoredWorkspace* const data =
          RestoredWorkspace::FromWebContents(tab->GetContents())) {
    restored = ChooseWorkspaceOfRestoredTab(data->id(), data->with_window());
    // It only counts the first time the tab is added to a window.
    tab->GetContents()->RemoveUserData(RestoredWorkspace::UserDataKey());
  }

  if (insertion_target_) {
    return *insertion_target_;
  }
  if (const std::optional<tab_groups::TabGroupId> group = tab->GetGroup()) {
    for (tabs::TabInterface* other : *tab_strip()) {
      if (other != tab && other->GetGroup() == group && tabs_.contains(other)) {
        return GetWorkspaceId(other);
      }
    }
  }
  if (restored) {
    return *std::move(restored);
  }
  tabs::TabInterface* const opener =
      tab_strip()->GetOpenerOfTabAt(tab_strip()->GetIndexOfTab(tab));
  return opener && tabs_.contains(opener) ? GetWorkspaceId(opener)
                                          : shown_workspace_;
}

std::string WorkspaceController::ChooseWorkspaceOfRestoredTab(
    const std::string& id,
    bool with_window) const {
  if (id.empty()) {
    return id;
  }
  if (service_->GetWorkspace(id)) {
    if (HasWorkspace(id)) {
      return id;
    }
    // Bring the workspace back, unless it is open somewhere else. For a single
    // tab only do so if that does not replace other tabs saved for it.
    if (!service_->FindController(id) &&
        (with_window || service_->GetSavedTabCount(id) == 0)) {
      return id;
    }
  }
  return with_window ? std::string() : shown_workspace_;
}

void WorkspaceController::SetWorkspace(tabs::TabInterface* tab,
                                       const std::string& id) {
  const auto it = tabs_.find(tab);
  if (it == tabs_.end() || it->second.state->workspace_id() == id) {
    return;
  }
  WorkspaceTabState& state = *it->second.state;
  ScheduleSave(state.workspace_id());
  state.set_workspace_id(id);
  ScheduleSave(id);

  // Let session restore know, too.
  if (SessionService* const session_service =
          SessionServiceFactory::GetForProfileIfExisting(
              browser_->GetProfile())) {
    session_service->AddTabExtraData(
        browser_->GetSessionID(),
        sessions::SessionTabHelper::IdForTab(tab->GetContents()),
        kWorkspaceExtraDataKey, id);
  }
}

void WorkspaceController::Update() {
  tabs::TabInterface* const active = tab_strip()->GetActiveTab();
  bool changed = false;
  if (active && tabs_.contains(active)) {
    const std::string& id = GetWorkspaceId(active);
    last_active_tabs_[id] = active->GetHandle();
    if (shown_workspace_ != id) {
      shown_workspace_ = id;
      changed = true;
    }
  }

  bool deselect = false;
  // Not all of `tabs_`: while a tab is being removed, its group is reported to
  // have changed when the tab strip no longer has the tab. Asking whether such a
  // tab is selected would be fatal.
  for (int i = 0; i < tab_strip()->count(); ++i) {
    const auto it = tabs_.find(tab_strip()->GetTabAtIndex(i));
    if (it == tabs_.end()) {
      continue;
    }
    WorkspaceTabState& state = *it->second.state;
    const bool hidden = state.workspace_id() != shown_workspace_;
    if (state.hidden() != hidden) {
      state.set_hidden(hidden);
      changed = true;
    }
    deselect |= hidden && tab_strip()->IsTabSelected(i);
  }
  if (deselect) {
    // The tab strip must not be changed while it reports a change.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&WorkspaceController::DeselectHiddenTabs,
                                  weak_factory_.GetWeakPtr()));
  }
  if (changed) {
    changed_callbacks_.Notify();
  }
}

void WorkspaceController::DeselectHiddenTabs() {
  // Commands for the selected tabs must not reach tabs that cannot be seen.
  for (int i = 0; i < tab_strip()->count(); ++i) {
    if (tab_strip()->IsTabSelected(i) && i != tab_strip()->active_index() &&
        IsTabHidden(tab_strip()->GetTabAtIndex(i))) {
      tab_strip()->DeselectTabAt(i);
    }
  }
}

tabs::TabInterface* WorkspaceController::FindTabToShow(
    const std::string& id) const {
  if (const auto it = last_active_tabs_.find(id);
      it != last_active_tabs_.end()) {
    tabs::TabInterface* const tab = it->second.Get();
    if (tab && tabs_.contains(tab) && GetWorkspaceId(tab) == id) {
      return tab;
    }
  }
  tabs::TabInterface* latest = nullptr;
  for (tabs::TabInterface* tab : *tab_strip()) {
    if (tabs_.contains(tab) && GetWorkspaceId(tab) == id &&
        (!latest || tab->GetLastActiveTime() > latest->GetLastActiveTime())) {
      latest = tab;
    }
  }
  return latest;
}

tabs::TabInterface* WorkspaceController::FindNeighbor(
    const std::set<tabs::TabInterface*>& excluded) const {
  const int active_index = tab_strip()->active_index();
  tabs::TabInterface* best = nullptr;
  // Tabs in collapsed groups are the last resort. Of two tabs that are equally
  // close, the one on the right wins, as when a tab is closed.
  std::pair<bool, int> best_rank;
  for (int i = 0; i < tab_strip()->count(); ++i) {
    tabs::TabInterface* const tab = tab_strip()->GetTabAtIndex(i);
    if (IsTabHidden(tab) || excluded.contains(tab)) {
      continue;
    }
    const int distance = 2 * std::abs(i - active_index) + (i < active_index);
    const std::pair<bool, int> rank(tab_strip()->IsTabCollapsed(i), distance);
    if (!best || rank < best_rank) {
      best = tab;
      best_rank = rank;
    }
  }
  return best;
}

void WorkspaceController::Activate(tabs::TabInterface* tab) {
  tab_strip()->ActivateTab(tab, GestureDetails());
}

void WorkspaceController::OpenNewTab(const std::string& id) {
  const base::AutoReset<std::optional<std::string>> resetter(&insertion_target_,
                                                             id);
  chrome::AddTabAt(browser_, GURL(), /*index=*/-1, /*foreground=*/true);
}

void WorkspaceController::OnTabsLoaded(
    const std::string& id,
    std::optional<WorkspaceSnapshot> snapshot) {
  if (closing_ || !service_->GetWorkspace(id)) {
    return;
  }
  // It may have been opened, here or elsewhere, while the file was read.
  if (!service_->FindController(id)) {
    if (snapshot) {
      OpenTabs(id, *snapshot);
    }
    if (!HasWorkspace(id)) {
      OpenNewTab(id);
      return;
    }
  }
  SwitchTo(id);
}

void WorkspaceController::OnTabsLoadedForMove(
    const std::vector<tabs::TabHandle>& tabs,
    const std::string& id,
    std::optional<WorkspaceSnapshot> snapshot) {
  if (closing_ || !service_->GetWorkspace(id)) {
    return;
  }
  if (WorkspaceController* const other = service_->FindController(id);
      other && other != this) {
    MoveTabsToWindow(tabs, *other, id);
    return;
  }
  if (snapshot && !HasWorkspace(id)) {
    OpenTabs(id, *snapshot);
  }
  MoveTabsWithinWindow(tabs, id);
}

void WorkspaceController::OpenTabs(const std::string& id,
                                   const WorkspaceSnapshot& snapshot) {
  const base::AutoReset<std::optional<std::string>> resetter(&insertion_target_,
                                                             id);
  TabStripModel* const strip = tab_strip();

  std::vector<tab_groups::TabGroupId> groups;
  for (size_t i = 0; i < snapshot.groups.size(); ++i) {
    groups.push_back(tab_groups::TabGroupId::GenerateNew());
  }
  for (const WorkspaceSnapshot::Tab& tab : snapshot.tabs) {
    std::optional<tab_groups::TabGroupId> group;
    if (tab.group && strip->SupportsTabGroups()) {
      group = groups[*tab.group];
    }
    content::WebContents* const contents = chrome::AddRestoredTab(
        browser_, tab.navigations, strip->count(), tab.selected_navigation,
        /*extension_app_id=*/std::string(), group, /*select=*/false, tab.pinned,
        base::TimeTicks(), tab.last_active, /*storage_namespace=*/nullptr,
        sessions::SerializedUserAgentOverride(), /*extra_data=*/{},
        /*from_session_restore=*/false, /*is_active_browser=*/std::nullopt);
    if (tab.active) {
      last_active_tabs_[id] =
          tabs::TabInterface::GetFromContents(contents)->GetHandle();
    }
  }
  for (size_t i = 0; i < groups.size(); ++i) {
    if (strip->SupportsTabGroups() &&
        strip->group_model()->ContainsTabGroup(groups[i])) {
      strip->ChangeTabGroupVisuals(groups[i], snapshot.groups[i].visual_data);
      ConnectSavedGroup(groups[i], snapshot.groups[i].saved_id);
    }
  }
}

void WorkspaceController::ConnectSavedGroup(const tab_groups::TabGroupId& group,
                                            const std::string& saved_id) {
  tab_groups::TabGroupSyncService* const service =
      tab_groups::TabGroupSyncServiceFactory::GetForProfile(
          browser_->GetProfile());
  if (!service) {
    return;
  }
  const base::Uuid uuid = base::Uuid::ParseLowercase(saved_id);
  const std::optional<tab_groups::SavedTabGroup> saved_group =
      uuid.is_valid() ? service->GetGroup(uuid) : std::nullopt;
  const size_t tab_count =
      tab_strip()->group_model()->GetTabGroup(group)->ListTabs().length();
  if (saved_group && !saved_group->local_group_id() &&
      saved_group->saved_tabs().size() <= tab_count) {
    service->ConnectLocalTabGroup(
        uuid, group, tab_groups::OpeningSource::kConnectOnSessionRestore);
  } else {
    service->SaveGroup(
        tab_groups::SavedTabGroupUtils::CreateSavedTabGroupFromLocalId(group));
  }
}

std::set<tabs::TabInterface*> WorkspaceController::GetTabsWithSplits(
    const std::vector<tabs::TabHandle>& handles) const {
  std::set<tabs::TabInterface*> tabs;
  for (tabs::TabHandle handle : handles) {
    tabs::TabInterface* const tab = handle.Get();
    if (!tab || !tabs_.contains(tab)) {
      continue;
    }
    tabs.insert(tab);
    if (const std::optional<split_tabs::SplitTabId> split = tab->GetSplit()) {
      for (tabs::TabInterface* other :
           tab_strip()->GetSplitData(*split)->ListTabs()) {
        tabs.insert(other);
      }
    }
  }
  return tabs;
}

void WorkspaceController::MoveTabsWithinWindow(
    const std::vector<tabs::TabHandle>& handles,
    const std::string& id) {
  TabStripModel* const strip = tab_strip();
  std::set<tabs::TabInterface*> moving = GetTabsWithSplits(handles);
  std::erase_if(moving, [&id](tabs::TabInterface* tab) {
    return GetWorkspaceId(tab) == id;
  });
  if (moving.empty()) {
    return;
  }

  // A group moves as a whole. Tabs that leave others behind leave the group.
  std::set<tab_groups::TabGroupId> split_groups;
  for (tabs::TabInterface* tab : *strip) {
    if (tab->GetGroup() && !moving.contains(tab)) {
      split_groups.insert(*tab->GetGroup());
    }
  }
  std::vector<int> ungroup;
  for (int i = 0; i < strip->count(); ++i) {
    tabs::TabInterface* const tab = strip->GetTabAtIndex(i);
    if (moving.contains(tab) && tab->GetGroup() &&
        split_groups.contains(*tab->GetGroup())) {
      ungroup.push_back(i);
    }
  }
  if (!ungroup.empty()) {
    strip->RemoveFromGroup(ungroup);
  }

  // Stay in the shown workspace, as long as it has a tab left to show.
  if (moving.contains(strip->GetActiveTab())) {
    if (tabs::TabInterface* const neighbor = FindNeighbor(moving)) {
      Activate(neighbor);
    }
  }
  for (tabs::TabInterface* tab : moving) {
    SetWorkspace(tab, id);
  }
  Update();
}

void WorkspaceController::MoveTabsToWindow(
    const std::vector<tabs::TabHandle>& handles,
    WorkspaceController& target,
    const std::string& id) {
  std::vector<int> indices;
  for (tabs::TabInterface* tab : GetTabsWithSplits(handles)) {
    indices.push_back(tab_strip()->GetIndexOfTab(tab));
  }
  std::ranges::sort(indices);
  const base::AutoReset<std::optional<std::string>> resetter(
      &target.insertion_target_, id);
  chrome::MoveTabsToExistingWindow(browser_, target.browser_, indices);
}

void WorkspaceController::ScheduleSave(const std::string& id) {
  if (id.empty() || closing_) {
    return;
  }
  changed_workspaces_.insert(id);
  if (!save_timer_.IsRunning()) {
    save_timer_.Start(FROM_HERE, kSaveDelay, this,
                      &WorkspaceController::SaveChangedWorkspaces);
  }
}

void WorkspaceController::SaveChangedWorkspaces() {
  for (const std::string& id : std::exchange(changed_workspaces_, {})) {
    // Its last tab may have moved to another window, which saves it then.
    WorkspaceController* const other = service_->FindController(id);
    if (!other || other == this) {
      service_->SaveTabs(id, TakeSnapshot(id));
    }
  }
}

WorkspaceSnapshot WorkspaceController::TakeSnapshot(
    const std::string& id) const {
  const tabs::TabInterface* const shown = FindTabToShow(id);
  tab_groups::TabGroupSyncService* const group_service =
      tab_groups::TabGroupSyncServiceFactory::GetForProfile(
          browser_->GetProfile());

  WorkspaceSnapshot snapshot;
  std::map<tab_groups::TabGroupId, int> groups;
  for (int i = 0; i < tab_strip()->count(); ++i) {
    tabs::TabInterface* const tab = tab_strip()->GetTabAtIndex(i);
    if (GetWorkspaceId(tab) != id) {
      continue;
    }
    WorkspaceSnapshot::Tab saved_tab;
    AddNavigations(tab->GetContents(), saved_tab);
    if (saved_tab.navigations.empty()) {
      continue;
    }
    saved_tab.pinned = tab->IsPinned();
    saved_tab.active = tab == shown;
    saved_tab.last_active = tab->GetLastActiveTime();
    if (const std::optional<tab_groups::TabGroupId> group =
            tab_strip()->GetPersistableTabGroupForTab(i)) {
      const auto [it, is_new] =
          groups.try_emplace(*group, static_cast<int>(snapshot.groups.size()));
      if (is_new) {
        const std::optional<tab_groups::SavedTabGroup> saved_group =
            group_service ? group_service->GetGroup(*group) : std::nullopt;
        snapshot.groups.push_back(
            {.visual_data = *tab_strip()
                                 ->group_model()
                                 ->GetTabGroup(*group)
                                 ->visual_data(),
             .saved_id = saved_group
                             ? saved_group->saved_guid().AsLowercaseString()
                             : std::string()});
      }
      saved_tab.group = it->second;
    }
    snapshot.tabs.push_back(std::move(saved_tab));
  }
  return snapshot;
}

}  // namespace lithium
