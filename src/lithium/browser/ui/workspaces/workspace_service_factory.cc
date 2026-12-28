// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_service_factory.h"

#include "base/no_destructor.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_selections.h"
#include "components/pref_registry/pref_registry_syncable.h"
#include "lithium/browser/ui/workspaces/workspace_service.h"

namespace lithium {

// static
WorkspaceService* WorkspaceServiceFactory::GetForProfile(Profile* profile) {
  return static_cast<WorkspaceService*>(
      GetInstance()->GetServiceForBrowserContext(profile, /*create=*/true));
}

// static
WorkspaceServiceFactory* WorkspaceServiceFactory::GetInstance() {
  static base::NoDestructor<WorkspaceServiceFactory> instance;
  return instance.get();
}

WorkspaceServiceFactory::WorkspaceServiceFactory()
    : ProfileKeyedServiceFactory(
          "LithiumWorkspaceService",
          ProfileSelections::Builder()
              .WithRegular(ProfileSelection::kOriginalOnly)
              .Build()) {}

WorkspaceServiceFactory::~WorkspaceServiceFactory() = default;

void WorkspaceServiceFactory::RegisterProfilePrefs(
    user_prefs::PrefRegistrySyncable* registry) {
  WorkspaceService::RegisterProfilePrefs(registry);
}

std::unique_ptr<KeyedService>
WorkspaceServiceFactory::BuildServiceInstanceForBrowserContext(
    content::BrowserContext* context) const {
  Profile* const profile = Profile::FromBrowserContext(context);
  return std::make_unique<WorkspaceService>(profile->GetPrefs(),
                                            profile->GetPath());
}

}  // namespace lithium
