// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_UTIL_H_
#define LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_UTIL_H_

#include <optional>
#include <string>

#include "brave/components/containers/core/browser/container_specifier.h"
#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "ui/base/window_open_disposition.h"

class BrowserWindowInterface;
class GURL;
class Profile;

namespace content {
class WebContents;
}  // namespace content

namespace url {
class Origin;
}  // namespace url

namespace lithium {

// Whether container menus should be offered in windows of `profile`. False in
// incognito and guest windows, which keep nothing anyway.
bool ShouldOfferContainers(Profile* profile);

// Whether `url` is something a container can hold: a web page, a blank page or
// the New Tab page. Browser pages such as settings always stay outside.
bool CanOpenInContainer(const GURL& url);

// Returns the id of the container `contents` is in, or an empty string.
std::string GetContainerId(content::WebContents* contents);

// Returns the container `contents` is in, or null.
containers::mojom::ContainerPtr GetContainer(content::WebContents* contents);

struct OpenInContainerOptions {
  // An empty specifier opens the page outside of any container.
  containers::ContainerSpecifier container;
  WindowOpenDisposition disposition = WindowOpenDisposition::kNewForegroundTab;
  // The page a link was on. Null for pages opened by the user.
  const url::Origin* initiator_origin = nullptr;
  // Where in the tab strip to insert the tab.
  std::optional<int> index;
};

// Opens `url` in a new tab of `browser`.
void OpenInContainer(BrowserWindowInterface* browser,
                     const GURL& url,
                     const OpenInContainerOptions& options);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_UTIL_H_
