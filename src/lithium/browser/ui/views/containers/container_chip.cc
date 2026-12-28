// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/containers/container_chip.h"

#include <string>

#include "base/functional/bind.h"
#include "base/strings/utf_string_conversions.h"
#include "brave/browser/containers/containers_service_factory.h"
#include "brave/browser/ui/containers/containers_icon_generator.h"
#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/grit/generated_resources.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "lithium/browser/ui/containers/container_menu.h"
#include "lithium/browser/ui/containers/container_util.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/resource/resource_scale_factor.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/animation/ink_drop_host.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/menu/menu_types.h"
#include "ui/views/widget/widget.h"

namespace lithium {

namespace {

constexpr int kIconSize = 14;
constexpr int kMaxWidth = 140;
constexpr int kCornerRadius = 3;
// Opacity of the container color behind the text.
constexpr SkAlpha kBackgroundAlpha = 0x40;

// Also reaches the views that have a layer of their own.
void SchedulePaintOfAll(views::View* view) {
  view->SchedulePaint();
  for (views::View* const child : view->children()) {
    SchedulePaintOfAll(child);
  }
}

}  // namespace

ContainerChip::ContainerChip(BrowserWindowInterface* browser)
    : views::LabelButton(base::BindRepeating(&ContainerChip::ShowMenu,
                                             base::Unretained(this))),
      browser_(browser) {
  SetVisible(false);
  SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(0, 5, 0, 6)));
  SetImageLabelSpacing(4);
  SetMaxSize(gfx::Size(kMaxWidth, 0));
  SetEnabledTextColors(kColorOmniboxText);
  SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  views::InstallRoundRectHighlightPathGenerator(this, gfx::Insets(),
                                                kCornerRadius);
  views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);

  if (browser_) {
    if (auto* service =
            ContainersServiceFactory::GetForProfile(browser_->GetProfile())) {
      observation_.Observe(service);
    }
  }
}

ContainerChip::~ContainerChip() = default;

void ContainerChip::Update(content::WebContents* contents) {
  const containers::mojom::ContainerPtr container =
      browser_ ? GetContainer(contents) : nullptr;
  SetVisible(!!container);
  if (!container) {
    return;
  }
  const std::u16string name = base::UTF8ToUTF16(container->name);
  SetText(name);
  SetImageModel(STATE_NORMAL,
                ui::ImageModel::FromImageSkia(containers::GenerateContainerIcon(
                    container->id, container->icon, container->background_color,
                    kIconSize, kIconSize - 4,
                    ui::GetScaleForMaxSupportedResourceScaleFactor(),
                    /*color_provider=*/nullptr)));
  SetBackground(views::CreateRoundedRectBackground(
      SkColorSetA(container->background_color, kBackgroundAlpha),
      kCornerRadius));
  const std::u16string description =
      l10n_util::GetStringFUTF16(IDS_LITHIUM_CONTAINER_CHIP_TOOLTIP, name);
  SetTooltipText(description);
  GetViewAccessibility().SetName(description);
}

void ContainerChip::OnContainersListChanged() {
  tabs::TabInterface* const tab = browser_->GetTabStripModel()->GetActiveTab();
  Update(tab ? tab->GetContents() : nullptr);
  // The tabs of the window show the colors of their containers.
  if (GetWidget()) {
    SchedulePaintOfAll(GetWidget()->GetRootView());
  }
}

void ContainerChip::ShowMenu() {
  TabStripModel* const tab_strip = browser_->GetTabStripModel();
  tabs::TabInterface* const tab = tab_strip->GetActiveTab();
  if (!tab) {
    return;
  }
  menu_runner_.reset();
  menu_ = ContainerMenu::CreateForTabs(tab_strip, {tab->GetHandle()});
  if (!menu_) {
    return;
  }
  menu_runner_ = std::make_unique<views::MenuRunner>(
      menu_->model(), views::MenuRunner::HAS_MNEMONICS);
  menu_runner_->RunMenuAt(
      GetWidget(), /*button_controller=*/nullptr, GetAnchorBoundsInScreen(),
      views::MenuAnchorPosition::kTopRight, ui::mojom::MenuSourceType::kNone);
}

BEGIN_METADATA(ContainerChip)
END_METADATA

}  // namespace lithium
