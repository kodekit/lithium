// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_CHIP_H_
#define LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_CHIP_H_

#include <memory>

#include "base/memory/raw_ptr.h"
#include "base/scoped_observation.h"
#include "brave/components/containers/core/browser/containers_service.h"
#include "brave/components/containers/core/browser/containers_service_observer.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/button/label_button.h"

class BrowserWindowInterface;

namespace content {
class WebContents;
}  // namespace content

namespace views {
class MenuRunner;
}  // namespace views

namespace lithium {

class ContainerMenu;

// The label in the address bar that names the container of the current tab.
// Clicking it offers to open the page in another container.
class ContainerChip : public views::LabelButton,
                      public containers::ContainersServiceObserver {
  METADATA_HEADER(ContainerChip, views::LabelButton)

 public:
  // `browser` may be null, in which case the chip never shows.
  explicit ContainerChip(BrowserWindowInterface* browser);
  ContainerChip(const ContainerChip&) = delete;
  ContainerChip& operator=(const ContainerChip&) = delete;
  ~ContainerChip() override;

  // Shows the container of `contents`, or hides the chip if it is in none.
  void Update(content::WebContents* contents);

  // containers::ContainersServiceObserver:
  void OnContainersListChanged() override;

 private:
  void ShowMenu();

  const raw_ptr<BrowserWindowInterface> browser_;
  std::unique_ptr<ContainerMenu> menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
  base::ScopedObservation<containers::ContainersService,
                          containers::ContainersServiceObserver>
      observation_{this};
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_CHIP_H_
