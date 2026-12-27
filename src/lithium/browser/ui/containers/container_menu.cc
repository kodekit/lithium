// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/containers/container_menu.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/ptr_util.h"
#include "brave/browser/containers/containers_service_factory.h"
#include "brave/components/containers/core/browser/containers_service.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "chrome/common/webui_url_constants.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "lithium/browser/ui/containers/container_dialogs.h"
#include "lithium/browser/ui/containers/container_util.h"
#include "ui/base/resource/resource_scale_factor.h"
#include "url/gurl.h"
#include "url/origin.h"

namespace lithium {

namespace {

void OpenNewTab(BrowserWindowInterface* browser,
                const containers::ContainerSpecifier& container) {
  OpenInContainer(browser, GURL(chrome::kChromeUINewTabURL),
                  {.container = container});
}

void OpenLink(const GURL& url,
              const url::Origin& initiator_origin,
              BrowserWindowInterface* browser,
              const containers::ContainerSpecifier& container) {
  OpenInContainer(browser, url,
                  {.container = container,
                   .disposition = WindowOpenDisposition::kNewBackgroundTab,
                   .initiator_origin = &initiator_origin});
}

void OpenCopies(const std::vector<tabs::TabHandle>& tabs,
                BrowserWindowInterface* browser,
                const containers::ContainerSpecifier& container) {
  TabStripModel* const tab_strip = browser->GetTabStripModel();
  std::vector<GURL> urls;
  int index = TabStripModel::kNoTab;
  for (tabs::TabHandle handle : tabs) {
    tabs::TabInterface* const tab = handle.Get();
    if (!tab) {
      continue;
    }
    const GURL& url = tab->GetContents()->GetVisibleURL();
    if (CanOpenInContainer(url)) {
      urls.push_back(url);
      index = std::max(index, tab_strip->GetIndexOfTab(tab));
    }
  }
  // The copies go right after the originals. Only the first one is shown.
  bool first = true;
  for (const GURL& url : urls) {
    OpenInContainer(
        browser, url,
        {.container = container,
         .disposition = first ? WindowOpenDisposition::kNewForegroundTab
                              : WindowOpenDisposition::kNewBackgroundTab,
         .index = ++index});
    first = false;
  }
}

}  // namespace

// static
std::unique_ptr<ContainerMenu> ContainerMenu::CreateForNewTab(
    BrowserWindowInterface* browser) {
  return Create(browser, {}, /*no_container_checked=*/false,
                base::BindRepeating(&OpenNewTab));
}

// static
std::unique_ptr<ContainerMenu> ContainerMenu::CreateForLink(
    BrowserWindowInterface* browser,
    const GURL& url,
    const url::Origin& initiator_origin,
    const std::string& current_container) {
  if (!CanOpenInContainer(url)) {
    return nullptr;
  }
  base::flat_set<std::string> current;
  if (!current_container.empty()) {
    current.insert(current_container);
  }
  return Create(browser, std::move(current), current_container.empty(),
                base::BindRepeating(&OpenLink, url, initiator_origin));
}

// static
std::unique_ptr<ContainerMenu> ContainerMenu::CreateForTabs(
    TabStripModel* tab_strip,
    const std::vector<tabs::TabHandle>& tabs) {
  base::flat_set<std::string> current;
  bool outside = false;
  bool eligible = false;
  for (tabs::TabHandle handle : tabs) {
    tabs::TabInterface* const tab = handle.Get();
    if (!tab) {
      continue;
    }
    eligible |= CanOpenInContainer(tab->GetContents()->GetVisibleURL());
    std::string id = GetContainerId(tab->GetContents());
    if (id.empty()) {
      outside = true;
    } else {
      current.insert(std::move(id));
    }
  }
  if (!eligible) {
    return nullptr;
  }
  return Create(tab_strip->delegate()->GetBrowserWindowInterface(),
                std::move(current), outside,
                base::BindRepeating(&OpenCopies, tabs));
}

// static
std::unique_ptr<ContainerMenu> ContainerMenu::Create(
    BrowserWindowInterface* browser,
    base::flat_set<std::string> current_ids,
    bool no_container_checked,
    SelectedCallback callback) {
  if (!browser || !ShouldOfferContainers(browser->GetProfile())) {
    return nullptr;
  }
  return base::WrapUnique(new ContainerMenu(browser, std::move(current_ids),
                                            no_container_checked,
                                            std::move(callback)));
}

ContainerMenu::ContainerMenu(BrowserWindowInterface* browser,
                             base::flat_set<std::string> current_ids,
                             bool no_container_checked,
                             SelectedCallback callback)
    : browser_(browser->GetWeakPtr()),
      current_ids_(std::move(current_ids)),
      no_container_checked_(no_container_checked),
      callback_(std::move(callback)) {
  // The model asks its delegate for details while it is being built, so it has
  // to come last.
  model_ = std::make_unique<containers::ContainersMenuModel>(
      *this, *ContainersServiceFactory::GetForProfile(browser->GetProfile()));
}

ContainerMenu::~ContainerMenu() = default;

void ContainerMenu::OnContainerSelected(
    const containers::mojom::ContainerPtr& container) {
  Select(containers::ContainerId(container->id));
}

void ContainerMenu::OnNoContainerSelected() {
  Select(containers::ContainerSpecifier());
}

void ContainerMenu::OnNewTemporaryContainerSelected() {
  if (!browser_) {
    return;
  }
  containers::ContainersService* const service =
      ContainersServiceFactory::GetForProfile(browser_->GetProfile());
  Select(containers::ContainerId(
      service->CreateAndPersistTemporaryContainer()->id));
}

base::flat_set<std::string> ContainerMenu::GetCurrentContainerIds() {
  return current_ids_;
}

bool ContainerMenu::IsNoContainerChecked() {
  return no_container_checked_;
}

void ContainerMenu::OnManageContainersSelected() {
  if (browser_) {
    ShowManageContainersDialog(browser_.get());
  }
}

float ContainerMenu::GetScaleFactor() {
  return ui::GetScaleForMaxSupportedResourceScaleFactor();
}

void ContainerMenu::Select(const containers::ContainerSpecifier& specifier) {
  if (browser_) {
    callback_.Run(browser_.get(), specifier);
  }
}

}  // namespace lithium
