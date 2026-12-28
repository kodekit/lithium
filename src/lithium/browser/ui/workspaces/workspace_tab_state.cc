// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_tab_state.h"

#include <utility>

#include "base/no_destructor.h"
#include "components/tabs/public/tab_interface.h"

namespace lithium {

DEFINE_USER_DATA(WorkspaceTabState);

WorkspaceTabState::WorkspaceTabState(tabs::TabInterface& tab,
                                     std::string workspace_id)
    : workspace_id_(std::move(workspace_id)),
      scoped_data_(tab.GetUnownedUserDataHost(), *this) {}

WorkspaceTabState::~WorkspaceTabState() = default;

const std::string& GetWorkspaceId(const tabs::TabInterface* tab) {
  static const base::NoDestructor<std::string> kMainWorkspace;
  const WorkspaceTabState* const state =
      tab ? WorkspaceTabState::Get(tab->GetUnownedUserDataHost()) : nullptr;
  return state ? state->workspace_id() : *kMainWorkspace;
}

bool IsTabHidden(const tabs::TabInterface* tab) {
  const WorkspaceTabState* const state =
      tab ? WorkspaceTabState::Get(tab->GetUnownedUserDataHost()) : nullptr;
  return state && state->hidden();
}

bool AreInSameWorkspace(const tabs::TabInterface* a,
                        const tabs::TabInterface* b) {
  const WorkspaceTabState* const state_a =
      a ? WorkspaceTabState::Get(a->GetUnownedUserDataHost()) : nullptr;
  const WorkspaceTabState* const state_b =
      b ? WorkspaceTabState::Get(b->GetUnownedUserDataHost()) : nullptr;
  return !state_a || !state_b ||
         state_a->workspace_id() == state_b->workspace_id();
}

}  // namespace lithium
