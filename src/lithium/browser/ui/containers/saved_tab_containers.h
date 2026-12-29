// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_CONTAINERS_SAVED_TAB_CONTAINERS_H_
#define LITHIUM_BROWSER_UI_CONTAINERS_SAVED_TAB_CONTAINERS_H_

#include <optional>

#include "components/saved_tab_groups/public/types.h"
#include "content/public/browser/storage_partition_config.h"

class PrefRegistrySimple;
class Profile;

namespace base {
class Uuid;
}  // namespace base

namespace content {
class WebContents;
}  // namespace content

namespace tab_groups {
class TabGroupSyncService;
}  // namespace tab_groups

namespace lithium {

// Saved tab groups only keep the address of each tab. These functions keep its
// container next to that, on this device, so that the tab opens in it again.

void RegisterSavedTabContainerPrefs(PrefRegistrySimple* registry);

// Call when a tab becomes the saved tab `saved_tab`.
void SaveContainerOfTab(const base::Uuid& saved_tab,
                        content::WebContents* contents);

// Call when the service has saved a tab that joined the group `group`.
void SaveContainerOfAddedTab(tab_groups::TabGroupSyncService* service,
                             const tab_groups::LocalTabGroupID& group,
                             const tab_groups::LocalTabID& tab,
                             content::WebContents* contents);

// Where to open a saved tab. Not set for tabs outside of containers and for
// those whose container was deleted.
std::optional<content::StoragePartitionConfig> GetPartitionOfSavedTab(
    Profile* profile,
    const base::Uuid& saved_tab);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_CONTAINERS_SAVED_TAB_CONTAINERS_H_
