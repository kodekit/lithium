// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/containers/container_util.h"

#include "base/feature_list.h"
#include "brave/browser/containers/container_specifier_utils.h"
#include "brave/browser/containers/containers_service_factory.h"
#include "brave/components/containers/content/browser/storage_partition_utils.h"
#include "brave/components/containers/core/browser/containers_service.h"
#include "brave/components/containers/core/browser/unknown_container.h"
#include "brave/components/containers/core/common/features.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/common/webui_url_constants.h"
#include "content/public/browser/storage_partition_config.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "content/public/common/url_constants.h"
#include "ui/base/page_transition_types.h"
#include "url/gurl.h"
#include "url/origin.h"

namespace lithium {

bool ShouldOfferContainers(Profile* profile) {
  if (!profile ||
      !base::FeatureList::IsEnabled(containers::features::kContainers)) {
    return false;
  }
  const containers::ContainersService* service =
      ContainersServiceFactory::GetForProfile(profile);
  return service && service->ShouldShowContainerControls();
}

bool CanOpenInContainer(const GURL& url) {
  if (url.SchemeIsHTTPOrHTTPS() || url.IsAboutBlank()) {
    return true;
  }
  return url.SchemeIs(content::kChromeUIScheme) &&
         (url.host() == chrome::kChromeUINewTabHost ||
          url.host() == chrome::kChromeUINewTabPageHost);
}

std::string GetContainerId(content::WebContents* contents) {
  if (!contents ||
      !base::FeatureList::IsEnabled(containers::features::kContainers)) {
    return std::string();
  }
  return containers::GetContainerIdForWebContents(contents);
}

containers::mojom::ContainerPtr GetContainer(content::WebContents* contents) {
  const std::string id = GetContainerId(contents);
  if (id.empty()) {
    return nullptr;
  }
  const containers::ContainersService* service =
      ContainersServiceFactory::GetForProfile(
          Profile::FromBrowserContext(contents->GetBrowserContext()));
  if (service) {
    if (auto container = service->GetRuntimeContainerById(id)) {
      return container;
    }
  }
  return containers::CreateUnknownContainer(id);
}

void OpenInContainer(BrowserWindowInterface* browser,
                     const GURL& url,
                     const OpenInContainerOptions& options) {
  Profile* const profile = browser->GetProfile();
  NavigateParams params(browser, url,
                        options.initiator_origin
                            ? ui::PAGE_TRANSITION_LINK
                            : ui::PAGE_TRANSITION_AUTO_BOOKMARK);
  params.disposition = options.disposition;
  params.window_action = NavigateParams::WindowAction::kShowWindow;
  params.storage_partition_config =
      containers::GetStoragePartitionConfigForContainerSpecifier(
          profile, options.container)
          .value_or(content::StoragePartitionConfig::CreateDefault(profile));
  if (options.initiator_origin) {
    // As when opening a link in another profile, the target does not get to
    // see which page it was opened from.
    params.initiator_origin = *options.initiator_origin;
    params.referrer = content::Referrer();
  }
  if (options.index) {
    params.tabstrip_index = *options.index;
  }
  Navigate(&params);
}

}  // namespace lithium
