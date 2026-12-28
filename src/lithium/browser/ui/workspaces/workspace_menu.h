// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_MENU_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_MENU_H_

#include <memory>
#include <string>
#include <vector>

#include "base/memory/weak_ptr.h"
#include "components/tabs/public/tab_interface.h"
#include "ui/menus/simple_menu_model.h"

class BrowserWindowInterface;

namespace lithium {

class WorkspaceController;

// Lists the workspaces.
class WorkspaceMenu : public ui::SimpleMenuModel,
                      public ui::SimpleMenuModel::Delegate {
 public:
  // For the menu item that opens the menu which moves tabs.
  static constexpr int kMoveToWorkspaceCommand = 53503;

  // Null when a window has no workspaces.
  // The menu that switches to another workspace, and manages them.
  static std::unique_ptr<WorkspaceMenu> CreateForSwitching(
      BrowserWindowInterface* browser);
  // The menu that moves tabs to another workspace.
  static std::unique_ptr<WorkspaceMenu> CreateForMovingTabs(
      BrowserWindowInterface* browser,
      std::vector<tabs::TabHandle> tabs);

  WorkspaceMenu(const WorkspaceMenu&) = delete;
  WorkspaceMenu& operator=(const WorkspaceMenu&) = delete;
  ~WorkspaceMenu() override;

  // ui::SimpleMenuModel::Delegate:
  bool IsCommandIdChecked(int command_id) const override;
  void ExecuteCommand(int command_id, int event_flags) override;

 private:
  // `tabs` is empty for the menu that switches.
  WorkspaceMenu(WorkspaceController& controller,
                std::vector<tabs::TabHandle> tabs);

  void AddWorkspace(WorkspaceController& controller,
                    const std::string& id,
                    const std::u16string& name);

  const base::WeakPtr<BrowserWindowInterface> browser_;
  const std::vector<tabs::TabHandle> tabs_;

  // The ids of the workspaces in the menu, the main workspace first.
  std::vector<std::string> ids_;
  const std::string shown_workspace_;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_MENU_H_
