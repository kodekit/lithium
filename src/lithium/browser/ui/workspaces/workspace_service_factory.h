// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SERVICE_FACTORY_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SERVICE_FACTORY_H_

#include <memory>

#include "chrome/browser/profiles/profile_keyed_service_factory.h"

class Profile;

namespace base {
template <typename T>
class NoDestructor;
}  // namespace base

namespace lithium {

class WorkspaceService;

// Only regular profiles have workspaces: they are kept on disk, which Incognito
// and guest windows must not do.
class WorkspaceServiceFactory : public ProfileKeyedServiceFactory {
 public:
  WorkspaceServiceFactory(const WorkspaceServiceFactory&) = delete;
  WorkspaceServiceFactory& operator=(const WorkspaceServiceFactory&) = delete;

  static WorkspaceService* GetForProfile(Profile* profile);
  static WorkspaceServiceFactory* GetInstance();

 private:
  friend base::NoDestructor<WorkspaceServiceFactory>;

  WorkspaceServiceFactory();
  ~WorkspaceServiceFactory() override;

  // BrowserContextKeyedServiceFactory:
  void RegisterProfilePrefs(
      user_prefs::PrefRegistrySyncable* registry) override;
  std::unique_ptr<KeyedService> BuildServiceInstanceForBrowserContext(
      content::BrowserContext* context) const override;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SERVICE_FACTORY_H_
