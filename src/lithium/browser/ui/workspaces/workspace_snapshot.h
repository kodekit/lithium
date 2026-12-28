// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SNAPSHOT_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SNAPSHOT_H_

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "base/containers/span.h"
#include "base/time/time.h"
#include "components/sessions/core/serialized_navigation_entry.h"
#include "components/tab_groups/tab_group_visual_data.h"

namespace lithium {

// The tabs of a workspace as they are kept on disk while no window shows it.
struct WorkspaceSnapshot {
  struct Tab {
    Tab();
    Tab(const Tab&);
    Tab(Tab&&);
    Tab& operator=(const Tab&);
    Tab& operator=(Tab&&);
    ~Tab();

    std::vector<sessions::SerializedNavigationEntry> navigations;
    // Position of the current page in `navigations`.
    int selected_navigation = 0;
    bool pinned = false;
    // Whether this is the tab to show when the workspace is opened.
    bool active = false;
    base::Time last_active;
    // Position of the tab's group in `groups`.
    std::optional<int> group;
  };

  struct Group {
    tab_groups::TabGroupVisualData visual_data;
    // Id of the saved tab group it is connected to. May be empty.
    std::string saved_id;
  };

  WorkspaceSnapshot();
  WorkspaceSnapshot(const WorkspaceSnapshot&);
  WorkspaceSnapshot(WorkspaceSnapshot&&);
  WorkspaceSnapshot& operator=(const WorkspaceSnapshot&);
  WorkspaceSnapshot& operator=(WorkspaceSnapshot&&);
  ~WorkspaceSnapshot();

  std::string Serialize() const;
  static std::optional<WorkspaceSnapshot> Parse(base::span<const uint8_t> data);

  std::vector<Tab> tabs;
  std::vector<Group> groups;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SNAPSHOT_H_
