// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_VIEWS_WORKSPACES_WORKSPACE_BUTTON_H_
#define LITHIUM_BROWSER_UI_VIEWS_WORKSPACES_WORKSPACE_BUTTON_H_

#include <memory>
#include <string>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "chrome/browser/ui/views/tabs/tab_strip_control_button.h"
#include "ui/base/metadata/metadata_header_macros.h"

class BrowserWindowInterface;

namespace views {
class MenuRunner;
}  // namespace views

namespace lithium {

class WorkspaceMenu;

// Shows the name of the workspace next to the tabs, and opens a menu to switch
// to another one.
class WorkspaceButton : public TabStripControlButton {
  METADATA_HEADER(WorkspaceButton, TabStripControlButton)

 public:
  // Returns null if windows like `browser` have no workspaces.
  static std::unique_ptr<WorkspaceButton> MaybeCreate(
      BrowserWindowInterface* browser);

  explicit WorkspaceButton(BrowserWindowInterface* browser);
  WorkspaceButton(const WorkspaceButton&) = delete;
  WorkspaceButton& operator=(const WorkspaceButton&) = delete;
  ~WorkspaceButton() override;

  // Whether there is space for the name. Without it, only the icon is shown.
  void SetHasSpaceForName(bool has_space);

  // TabStripControlButton:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void Layout(PassKey) override;

 private:
  void Update();
  void ShowMenu();

  const raw_ptr<BrowserWindowInterface> browser_;
  bool has_space_for_name_ = true;
  std::unique_ptr<WorkspaceMenu> menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
  base::CallbackListSubscription subscription_;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_VIEWS_WORKSPACES_WORKSPACE_BUTTON_H_
