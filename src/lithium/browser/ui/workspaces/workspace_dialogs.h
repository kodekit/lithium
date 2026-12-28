// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_DIALOGS_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_DIALOGS_H_

#include <string>
#include <vector>

#include "components/tabs/public/tab_interface.h"

class BrowserWindowInterface;

namespace lithium {

// Asks for a name and creates a workspace. It receives `tabs` if there are any,
// and is shown otherwise.
void ShowNewWorkspaceDialog(BrowserWindowInterface* browser,
                            const std::vector<tabs::TabHandle>& tabs);

void ShowRenameWorkspaceDialog(BrowserWindowInterface* browser,
                               const std::string& id);

void ShowDeleteWorkspaceDialog(BrowserWindowInterface* browser,
                               const std::string& id);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_DIALOGS_H_
