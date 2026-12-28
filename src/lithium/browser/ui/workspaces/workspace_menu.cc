// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_menu.h"

#include <optional>
#include <utility>

#include "base/i18n/number_formatting.h"
#include "base/memory/ptr_util.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/grit/generated_resources.h"
#include "lithium/browser/ui/workspaces/workspace_controller.h"
#include "lithium/browser/ui/workspaces/workspace_dialogs.h"
#include "lithium/browser/ui/workspaces/workspace_service.h"
#include "ui/base/accelerators/menu_label_accelerator_util.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/gfx/text_elider.h"

namespace lithium {

namespace {

// These share a menu with the commands of the tab context menu, so they must
// not overlap with those, see tab_menu_model.h.
constexpr int kNewWorkspace = 53500;
constexpr int kRenameWorkspace = 53501;
constexpr int kDeleteWorkspace = 53502;
constexpr int kFirstWorkspace = 53510;
constexpr int kLastWorkspace = 54009;

constexpr size_t kMaxNameLength = 40;

std::u16string GetLabel(const std::u16string& name) {
  return ui::EscapeMenuLabelAmpersands(
      gfx::TruncateString(name, kMaxNameLength, gfx::CHARACTER_BREAK));
}

}  // namespace

// static
std::unique_ptr<WorkspaceMenu> WorkspaceMenu::CreateForSwitching(
    BrowserWindowInterface* browser) {
  return CreateForMovingTabs(browser, {});
}

// static
std::unique_ptr<WorkspaceMenu> WorkspaceMenu::CreateForMovingTabs(
    BrowserWindowInterface* browser,
    std::vector<tabs::TabHandle> tabs) {
  WorkspaceController* const controller = WorkspaceController::From(browser);
  return controller
             ? base::WrapUnique(new WorkspaceMenu(*controller, std::move(tabs)))
             : nullptr;
}

WorkspaceMenu::WorkspaceMenu(WorkspaceController& controller,
                             std::vector<tabs::TabHandle> tabs)
    : ui::SimpleMenuModel(this),
      browser_(controller.browser()->GetWeakPtr()),
      tabs_(std::move(tabs)),
      shown_workspace_(controller.shown_workspace()) {
  AddWorkspace(controller, std::string(),
               l10n_util::GetStringUTF16(IDS_LITHIUM_MAIN_WORKSPACE));
  for (const Workspace& workspace : controller.service()->GetWorkspaces()) {
    if (kFirstWorkspace + static_cast<int>(ids_.size()) > kLastWorkspace) {
      break;
    }
    AddWorkspace(controller, workspace.id, workspace.name);
  }

  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItem(kNewWorkspace, l10n_util::GetStringUTF16(IDS_LITHIUM_NEW_WORKSPACE));
  if (!tabs_.empty()) {
    return;
  }
  if (const std::optional<Workspace> shown =
          controller.service()->GetWorkspace(shown_workspace_)) {
    const std::u16string label = GetLabel(shown->name);
    AddItem(kRenameWorkspace,
            l10n_util::GetStringFUTF16(IDS_LITHIUM_RENAME_WORKSPACE, label));
    AddItem(kDeleteWorkspace,
            l10n_util::GetStringFUTF16(IDS_LITHIUM_DELETE_WORKSPACE, label));
  }
}

WorkspaceMenu::~WorkspaceMenu() = default;

bool WorkspaceMenu::IsCommandIdChecked(int command_id) const {
  // A tab context menu is about tabs that can be seen, so those are in the
  // shown workspace, too.
  return command_id >= kFirstWorkspace &&
         ids_[command_id - kFirstWorkspace] == shown_workspace_;
}

void WorkspaceMenu::ExecuteCommand(int command_id, int event_flags) {
  WorkspaceController* const controller =
      WorkspaceController::From(browser_.get());
  if (!controller) {
    return;
  }
  switch (command_id) {
    case kNewWorkspace:
      ShowNewWorkspaceDialog(browser_.get(), tabs_);
      break;
    case kRenameWorkspace:
      ShowRenameWorkspaceDialog(browser_.get(), shown_workspace_);
      break;
    case kDeleteWorkspace:
      ShowDeleteWorkspaceDialog(browser_.get(), shown_workspace_);
      break;
    default: {
      // This menu may go away along with the tab it was opened for.
      const std::string id = ids_[command_id - kFirstWorkspace];
      if (tabs_.empty()) {
        controller->SwitchTo(id);
      } else {
        controller->MoveTabs(std::vector(tabs_), id);
      }
      break;
    }
  }
}

void WorkspaceMenu::AddWorkspace(WorkspaceController& controller,
                                 const std::string& id,
                                 const std::u16string& name) {
  AddCheckItem(kFirstWorkspace + static_cast<int>(ids_.size()), GetLabel(name));
  ids_.push_back(id);
  if (const int count = controller.GetTabCount(id); count > 0) {
    SetMinorText(GetItemCount() - 1, base::FormatNumber(count));
  }
}

}  // namespace lithium
