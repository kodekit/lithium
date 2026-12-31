// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/workspaces/workspace_button.h"

#include <algorithm>
#include <optional>
#include <utility>

#include "base/functional/bind.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/grit/generated_resources.h"
#include "lithium/browser/ui/workspaces/workspace_controller.h"
#include "lithium/browser/ui/workspaces/workspace_menu.h"
#include "lithium/browser/ui/workspaces/workspace_service.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/text_constants.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/menu/menu_types.h"
#include "ui/views/style/typography.h"

namespace lithium {

namespace {

constexpr int kHorizontalPadding = 6;
constexpr int kIconSpacing = 4;
// Next to vertical tabs, which give it their own width.
constexpr int kMaxWidth = 160;

}  // namespace

// static
std::unique_ptr<WorkspaceButton> WorkspaceButton::MaybeCreate(
    BrowserWindowInterface* browser) {
  return WorkspaceController::From(browser)
             ? std::make_unique<WorkspaceButton>(browser)
             : nullptr;
}

WorkspaceButton::WorkspaceButton(BrowserWindowInterface* browser)
    : TabStripControlButton(browser, PressedCallback(), kGridViewIcon),
      browser_(browser) {
  SetButtonController(std::make_unique<views::MenuButtonController>(
      this,
      base::BindRepeating(&WorkspaceButton::ShowMenu, base::Unretained(this)),
      std::make_unique<views::Button::DefaultButtonControllerDelegate>(this)));
  SetImageLabelSpacing(kIconSpacing);
  SetLabelStyle(views::style::STYLE_BODY_4_MEDIUM);
  label()->SetElideBehavior(gfx::ELIDE_TAIL);
  GetViewAccessibility().SetHasPopup(ax::mojom::HasPopup::kMenu);

  subscription_ = WorkspaceController::From(browser)->RegisterChangedCallback(
      base::BindRepeating(&WorkspaceButton::Update, base::Unretained(this)));
  Update();
}

WorkspaceButton::~WorkspaceButton() = default;

void WorkspaceButton::SetHasSpaceForName(bool has_space) {
  if (has_space_for_name_ != has_space) {
    has_space_for_name_ = has_space;
    Update();
  }
}

gfx::Size WorkspaceButton::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  gfx::Size size =
      TabStripControlButton::CalculatePreferredSize(available_size);
  if (!GetText().empty()) {
    size.set_width(
        GetInsets().width() +
        std::min(2 * kHorizontalPadding + kIconSize + kIconSpacing +
                     label()->GetPreferredSize(views::SizeBounds()).width(),
                 kMaxWidth));
  }
  return size;
}

void WorkspaceButton::Layout(PassKey) {
  LayoutSuperclass<TabStripControlButton>(this);
  if (GetText().empty()) {
    return;
  }
  // The icon and the name begin at the start of the button.
  const gfx::Rect bounds = GetContentsBounds();
  views::View* const icon = image_container_view();
  icon->SetX(bounds.x() + kHorizontalPadding);
  const int label_x = icon->bounds().right() + kIconSpacing;
  label()->SetBounds(label_x, bounds.y(),
                     std::max(0, bounds.right() - kHorizontalPadding - label_x),
                     bounds.height());
}

void WorkspaceButton::Update() {
  WorkspaceController* const controller = WorkspaceController::From(browser_);
  if (!controller) {
    return;
  }
  const std::optional<Workspace> workspace =
      controller->service()->GetWorkspace(controller->shown_workspace());
  const std::u16string name =
      workspace ? workspace->name
                : l10n_util::GetStringUTF16(IDS_LITHIUM_MAIN_WORKSPACE);

  const std::u16string tooltip =
      workspace
          ? l10n_util::GetStringFUTF16(IDS_LITHIUM_WORKSPACE_TOOLTIP, name)
          : l10n_util::GetStringUTF16(IDS_LITHIUM_WORKSPACES);
  SetTooltipText(tooltip);
  GetViewAccessibility().SetName(tooltip);

  const std::u16string text = has_space_for_name_ ? name : std::u16string();
  if (GetText() != text) {
    SetText(text);
    UpdateColors();
    PreferredSizeChanged();
  }
}

void WorkspaceButton::ShowMenu() {
  menu_runner_.reset();
  menu_ = WorkspaceMenu::CreateForSwitching(browser_);
  if (!menu_) {
    return;
  }
  menu_runner_ = std::make_unique<views::MenuRunner>(
      menu_.get(), views::MenuRunner::HAS_MNEMONICS);
  menu_runner_->RunMenuAt(
      GetWidget(),
      static_cast<views::MenuButtonController*>(button_controller()),
      GetAnchorBoundsInScreen(), views::MenuAnchorPosition::kTopLeft,
      ui::mojom::MenuSourceType::kNone);
}

BEGIN_METADATA(WorkspaceButton)
END_METADATA

}  // namespace lithium
