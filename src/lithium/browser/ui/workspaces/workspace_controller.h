// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_CONTROLLER_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_CONTROLLER_H_

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/tab_interface.h"
#include "lithium/browser/ui/workspaces/workspace_service.h"
#include "ui/base/unowned_user_data/scoped_unowned_user_data.h"

class BrowserWindowInterface;
class TabStripModel;

namespace lithium {

class WorkspaceTabState;
struct WorkspaceSnapshot;

// Shows one workspace at a time in a browser window.
//
// The tabs of all workspaces that are open in the window are in its one
// TabStripModel. Those that are not part of the shown workspace are marked as
// hidden, and the tab strip leaves them out. The shown workspace is always the
// one of the active tab, so activating a hidden tab, for example from the tab
// search, switches to its workspace.
class WorkspaceController : public TabStripModelObserver,
                            public WorkspaceService::Observer {
 public:
  DECLARE_USER_DATA(WorkspaceController);

  // Returns null if windows like `browser` have no workspaces.
  static std::unique_ptr<WorkspaceController> MaybeCreate(
      BrowserWindowInterface* browser);

  WorkspaceController(BrowserWindowInterface* browser,
                      WorkspaceService* service);
  WorkspaceController(const WorkspaceController&) = delete;
  WorkspaceController& operator=(const WorkspaceController&) = delete;
  ~WorkspaceController() override;

  // Accepts null.
  static WorkspaceController* From(BrowserWindowInterface* browser);

  // Starts following the tabs of the window. Called once the tab strip exists,
  // which has to hear about new tabs first.
  void StartObserving();

  WorkspaceService* service() { return service_; }
  BrowserWindowInterface* browser() { return browser_; }

  const std::string& shown_workspace() const { return shown_workspace_; }

  // Whether workspace `id` is open in this window, shown or not.
  bool HasWorkspace(const std::string& id) const;

  // The number of tabs of a workspace, wherever it is open. For the main
  // workspace, that of this window.
  int GetTabCount(const std::string& id) const;

  // Shows a workspace. If it is open in another window, that comes to the
  // front instead.
  void SwitchTo(const std::string& id);

  // Moves tabs of this window to another workspace.
  void MoveTabs(const std::vector<tabs::TabHandle>& tabs,
                const std::string& id);

  // Closes the tabs of a workspace and deletes it.
  void DeleteWorkspace(const std::string& id);

  // Puts a tab group, which was opened while restoring a window, into the
  // workspace the restored window had it in.
  void SetWorkspaceOfRestoredGroup(
      const tab_groups::TabGroupId& group,
      const std::map<std::string, std::string>& extra_data);

  // `callback` runs when tabs were hidden or shown, when another workspace is
  // shown, and when the list of workspaces changed.
  base::CallbackListSubscription RegisterChangedCallback(
      base::RepeatingClosure callback);

  // TabStripModelObserver:
  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override;
  void OnTabChangedAt(tabs::TabInterface* tab,
                      TabChangeType change_type) override;
  void OnTabPinnedStateChanged(tabs::TabInterface* tab, int index) override;
  void TabGroupedStateChanged(TabStripModel* tab_strip_model,
                              std::optional<tab_groups::TabGroupId> old_group,
                              std::optional<tab_groups::TabGroupId> new_group,
                              tabs::TabInterface* tab,
                              int index) override;
  void OnTabGroupChanged(const TabGroupChange& change) override;
  void OnSplitTabChanged(const SplitTabChange& change) override;
  void WillCloseAllTabs(TabStripModel* tab_strip_model) override;
  void CloseAllTabsStopped(TabStripModel* tab_strip_model,
                           CloseAllStoppedReason reason) override;
  void OnTabStripModelDestroyed(TabStripModel* tab_strip_model) override;

  // WorkspaceService::Observer:
  void OnWorkspacesChanged() override;

 private:
  struct TabRecord {
    TabRecord();
    TabRecord(TabRecord&&);
    TabRecord& operator=(TabRecord&&);
    ~TabRecord();

    std::unique_ptr<WorkspaceTabState> state;
    // The page that was open when the tab was last looked at.
    int entry_id = 0;
  };

  TabStripModel* tab_strip() const;

  // Decides about a tab that is new in this window.
  void AddTab(tabs::TabInterface* tab);
  std::string ChooseWorkspace(tabs::TabInterface* tab);
  std::string ChooseWorkspaceOfRestoredTab(const std::string& id,
                                           bool with_window) const;

  void SetWorkspace(tabs::TabInterface* tab, const std::string& id);

  // Makes the shown workspace that of the active tab, and hides the others.
  void Update();
  void DeselectHiddenTabs();

  // Returns the tab to activate when `id` gets shown, or null if none is open.
  tabs::TabInterface* FindTabToShow(const std::string& id) const;
  // Returns the tab of the shown workspace that is closest to the active one
  // and not in `excluded`.
  tabs::TabInterface* FindNeighbor(
      const std::set<tabs::TabInterface*>& excluded) const;

  void Activate(tabs::TabInterface* tab);
  void OpenNewTab(const std::string& id);
  void OnTabsLoaded(const std::string& id,
                    std::optional<WorkspaceSnapshot> snapshot);
  void OnTabsLoadedForMove(const std::vector<tabs::TabHandle>& tabs,
                           const std::string& id,
                           std::optional<WorkspaceSnapshot> snapshot);
  // Opens saved tabs in the background.
  void OpenTabs(const std::string& id, const WorkspaceSnapshot& snapshot);
  void ConnectSavedGroup(const tab_groups::TabGroupId& group,
                         const std::string& saved_id);

  // Returns the tabs that are still open here, with the other tabs of their
  // split views.
  std::set<tabs::TabInterface*> GetTabsWithSplits(
      const std::vector<tabs::TabHandle>& handles) const;
  void MoveTabsWithinWindow(const std::vector<tabs::TabHandle>& handles,
                            const std::string& id);
  void MoveTabsToWindow(const std::vector<tabs::TabHandle>& handles,
                        WorkspaceController& target,
                        const std::string& id);

  // Saves the tabs of a workspace soon.
  void ScheduleSave(const std::string& id);
  void SaveChangedWorkspaces();
  WorkspaceSnapshot TakeSnapshot(const std::string& id) const;

  const raw_ptr<BrowserWindowInterface> browser_;
  const raw_ptr<WorkspaceService> service_;

  std::map<tabs::TabInterface*, TabRecord> tabs_;
  std::string shown_workspace_;
  std::map<std::string, tabs::TabHandle> last_active_tabs_;

  // Set while tabs are added that belong to a certain workspace.
  std::optional<std::string> insertion_target_;

  // Set once the window closes. Its workspaces keep the tabs they had.
  bool closing_ = false;

  std::set<std::string> changed_workspaces_;
  base::OneShotTimer save_timer_;

  base::RepeatingClosureList changed_callbacks_;
  base::ScopedObservation<WorkspaceService, WorkspaceService::Observer>
      service_observation_{this};
  ui::ScopedUnownedUserData<WorkspaceController> scoped_data_;
  base::WeakPtrFactory<WorkspaceController> weak_factory_{this};
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_CONTROLLER_H_
