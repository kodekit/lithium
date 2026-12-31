// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_PREFS_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_PREFS_H_

#include <string>

#include "base/containers/flat_set.h"

class PrefService;

namespace lithium {

// The workspaces, in the order of the menu: a list of dictionaries with these
// keys.
inline constexpr char kWorkspacesPref[] = "lithium.workspaces.list";
inline constexpr char kWorkspaceIdKey[] = "id";
inline constexpr char kWorkspaceNameKey[] = "name";
inline constexpr char kWorkspaceTabCountKey[] = "tabs";
inline constexpr char kWorkspaceContainersKey[] = "containers";

// The width of the workspaces button in a horizontal tab strip.
inline constexpr char kWorkspacesButtonWidthPref[] =
    "lithium.workspaces.button_width";
inline constexpr int kDefaultWorkspacesButtonWidth = 140;

// Returns the ids of the containers that the saved tabs of workspaces are in.
// Their data must be kept.
base::flat_set<std::string> GetSavedContainerIds(const PrefService* prefs);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_PREFS_H_
