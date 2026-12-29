// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/containers/saved_tab_containers.h"

#include <set>
#include <string>
#include <vector>

#include "base/feature_list.h"
#include "base/uuid.h"
#include "base/values.h"
#include "brave/browser/containers/container_specifier_utils.h"
#include "brave/browser/containers/containers_service_factory.h"
#include "brave/components/containers/content/browser/storage_partition_utils.h"
#include "brave/components/containers/core/browser/container_specifier.h"
#include "brave/components/containers/core/browser/containers_service.h"
#include "brave/components/containers/core/common/features.h"
#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "components/saved_tab_groups/public/saved_tab_group.h"
#include "components/saved_tab_groups/public/saved_tab_group_tab.h"
#include "components/saved_tab_groups/public/tab_group_sync_service.h"
#include "content/public/browser/web_contents.h"

namespace lithium {

namespace {

// Maps the ids of saved tabs to the ids of their containers.
constexpr char kSavedTabContainers[] = "lithium.containers.saved_tabs";

void RemoveForgottenTabs(tab_groups::TabGroupSyncService* service,
                         base::DictValue& containers) {
  std::set<std::string> saved_tabs;
  for (const tab_groups::SavedTabGroup& group : service->GetAllGroups()) {
    for (const tab_groups::SavedTabGroupTab& tab : group.saved_tabs()) {
      saved_tabs.insert(tab.saved_tab_guid().AsLowercaseString());
    }
  }
  std::vector<std::string> forgotten;
  for (const auto [tab, container] : containers) {
    if (!saved_tabs.contains(tab)) {
      forgotten.push_back(tab);
    }
  }
  for (const std::string& tab : forgotten) {
    containers.Remove(tab);
  }
}

}  // namespace

void RegisterSavedTabContainerPrefs(PrefRegistrySimple* registry) {
  registry->RegisterDictionaryPref(kSavedTabContainers);
}

void SaveContainerOfTab(const base::Uuid& saved_tab,
                        content::WebContents* contents) {
  if (!base::FeatureList::IsEnabled(containers::features::kContainers)) {
    return;
  }
  const std::string container =
      containers::GetContainerIdForWebContents(contents);
  Profile* const profile =
      Profile::FromBrowserContext(contents->GetBrowserContext());
  if (container.empty() || profile->IsOffTheRecord()) {
    return;
  }
  ScopedDictPrefUpdate(profile->GetPrefs(), kSavedTabContainers)
      ->Set(saved_tab.AsLowercaseString(), container);
}

void SaveContainerOfAddedTab(tab_groups::TabGroupSyncService* service,
                             const tab_groups::LocalTabGroupID& group,
                             const tab_groups::LocalTabID& tab,
                             content::WebContents* contents) {
  Profile* const profile =
      Profile::FromBrowserContext(contents->GetBrowserContext());
  if (profile->IsOffTheRecord()) {
    return;
  }
  if (!profile->GetPrefs()->GetDict(kSavedTabContainers).empty()) {
    ScopedDictPrefUpdate update(profile->GetPrefs(), kSavedTabContainers);
    RemoveForgottenTabs(service, update.Get());
  }
  const std::optional<tab_groups::SavedTabGroup> saved_group =
      service->GetGroup(group);
  const tab_groups::SavedTabGroupTab* const saved_tab =
      saved_group ? saved_group->GetTab(tab) : nullptr;
  if (saved_tab) {
    SaveContainerOfTab(saved_tab->saved_tab_guid(), contents);
  }
}

std::optional<content::StoragePartitionConfig> GetPartitionOfSavedTab(
    Profile* profile,
    const base::Uuid& saved_tab) {
  const std::string* const container =
      profile->GetPrefs()
          ->GetDict(kSavedTabContainers)
          .FindString(saved_tab.AsLowercaseString());
  const auto* const service = ContainersServiceFactory::GetForProfile(profile);
  if (!container || !service || !service->GetRuntimeContainerById(*container)) {
    return std::nullopt;
  }
  return containers::GetStoragePartitionConfigForContainerSpecifier(
      profile, containers::ContainerId(*container));
}

}  // namespace lithium
