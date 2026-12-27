// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_DIALOGS_H_
#define LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_DIALOGS_H_

class BrowserWindowInterface;

namespace lithium {

// Shows the list of containers, with buttons to add, edit and delete them.
void ShowManageContainersDialog(BrowserWindowInterface* browser);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_DIALOGS_H_
