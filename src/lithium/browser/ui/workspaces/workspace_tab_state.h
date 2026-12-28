// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_TAB_STATE_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_TAB_STATE_H_

#include <string>
#include <utility>

#include "ui/base/unowned_user_data/scoped_unowned_user_data.h"

namespace tabs {
class TabInterface;
}  // namespace tabs

namespace lithium {

// The workspace a tab belongs to. An empty id stands for the main workspace,
// the one every window has. Owned and changed by the WorkspaceController of the
// window the tab is in.
class WorkspaceTabState {
 public:
  DECLARE_USER_DATA(WorkspaceTabState);

  WorkspaceTabState(tabs::TabInterface& tab, std::string workspace_id);
  WorkspaceTabState(const WorkspaceTabState&) = delete;
  WorkspaceTabState& operator=(const WorkspaceTabState&) = delete;
  ~WorkspaceTabState();

  const std::string& workspace_id() const { return workspace_id_; }
  void set_workspace_id(std::string id) { workspace_id_ = std::move(id); }

  // Whether the tab strip leaves the tab out, because the window currently
  // shows another workspace.
  bool hidden() const { return hidden_; }
  void set_hidden(bool hidden) { hidden_ = hidden; }

 private:
  std::string workspace_id_;
  bool hidden_ = false;
  ui::ScopedUnownedUserData<WorkspaceTabState> scoped_data_;
};

// These accept null and tabs of windows without workspaces.
const std::string& GetWorkspaceId(const tabs::TabInterface* tab);
bool IsTabHidden(const tabs::TabInterface* tab);
bool AreInSameWorkspace(const tabs::TabInterface* a,
                        const tabs::TabInterface* b);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_TAB_STATE_H_
