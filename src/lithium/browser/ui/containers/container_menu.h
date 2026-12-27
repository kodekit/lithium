// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_MENU_H_
#define LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_MENU_H_

#include <memory>
#include <string>
#include <vector>

#include "base/containers/flat_set.h"
#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "brave/browser/ui/containers/containers_menu_model.h"
#include "brave/components/containers/core/browser/container_specifier.h"

class BrowserWindowInterface;
class GURL;
class TabStripModel;

namespace tabs {
class TabHandle;
}  // namespace tabs

namespace ui {
class MenuModel;
}  // namespace ui

namespace url {
class Origin;
}  // namespace url

namespace lithium {

// A submenu that lists the containers, for use inside other menus.
class ContainerMenu : public containers::ContainersMenuModel::Delegate {
 public:
  // Null when containers are not available in this window.
  // "New Tab in Container", for the New Tab button and the app menu.
  static std::unique_ptr<ContainerMenu> CreateForNewTab(
      BrowserWindowInterface* browser);
  // "Open Link in Container", for links on a page inside `current_container`.
  static std::unique_ptr<ContainerMenu> CreateForLink(
      BrowserWindowInterface* browser,
      const GURL& url,
      const url::Origin& initiator_origin,
      const std::string& current_container);
  // "Open a Copy in Container", for the tabs a tab context menu acts on.
  static std::unique_ptr<ContainerMenu> CreateForTabs(
      TabStripModel* tab_strip,
      const std::vector<tabs::TabHandle>& tabs);

  ContainerMenu(const ContainerMenu&) = delete;
  ContainerMenu& operator=(const ContainerMenu&) = delete;
  ~ContainerMenu() override;

  ui::SimpleMenuModel* model() { return model_.get(); }

  // containers::ContainersMenuModel::Delegate:
  void OnContainerSelected(
      const containers::mojom::ContainerPtr& container) override;
  void OnNoContainerSelected() override;
  void OnNewTemporaryContainerSelected() override;
  base::flat_set<std::string> GetCurrentContainerIds() override;
  bool IsNoContainerChecked() override;
  void OnManageContainersSelected() override;
  float GetScaleFactor() override;

 private:
  using SelectedCallback =
      base::RepeatingCallback<void(BrowserWindowInterface*,
                                   const containers::ContainerSpecifier&)>;

  static std::unique_ptr<ContainerMenu> Create(
      BrowserWindowInterface* browser,
      base::flat_set<std::string> current_ids,
      bool no_container_checked,
      SelectedCallback callback);

  ContainerMenu(BrowserWindowInterface* browser,
                base::flat_set<std::string> current_ids,
                bool no_container_checked,
                SelectedCallback callback);

  void Select(const containers::ContainerSpecifier& specifier);

  // Menus can outlive their window by a moment while it closes.
  const base::WeakPtr<BrowserWindowInterface> browser_;
  const base::flat_set<std::string> current_ids_;
  const bool no_container_checked_;
  const SelectedCallback callback_;
  std::unique_ptr<containers::ContainersMenuModel> model_;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_CONTAINERS_CONTAINER_MENU_H_
