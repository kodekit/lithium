// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/workspaces/workspace_bar.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/location.h"
#include "base/task/sequenced_task_runner.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "components/prefs/pref_service.h"
#include "lithium/browser/ui/views/workspaces/workspace_button.h"
#include "lithium/browser/ui/workspaces/workspace_prefs.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_provider.h"
#include "ui/events/event.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/border.h"
#include "ui/views/controls/resize_area.h"
#include "ui/views/interaction/element_tracker_views.h"
#include "ui/views/view_class_properties.h"

namespace lithium {

namespace {

constexpr int kMinWidth = 100;
constexpr int kMaxWidth = 320;

// The divider is a line in the middle of an area that is easy to grab.
constexpr int kDividerWidth = 9;
constexpr int kDividerLineHeight = 16;

// The address bar is not made narrower than this to align it.
constexpr int kMinAddressBarWidth = 300;

int ClampWidth(int width) {
  return std::clamp(width, kMinWidth, kMaxWidth);
}

class WorkspaceDivider : public views::ResizeArea {
  METADATA_HEADER(WorkspaceDivider, views::ResizeArea)

 public:
  explicit WorkspaceDivider(WorkspaceBar* bar)
      : views::ResizeArea(bar), bar_(bar) {}
  ~WorkspaceDivider() override = default;

  // views::ResizeArea:
  bool OnMousePressed(const ui::MouseEvent& event) override {
    if (event.IsOnlyLeftMouseButton() &&
        event.flags() & ui::EF_IS_DOUBLE_CLICK) {
      bar_->ResetWidth();
      return false;
    }
    return views::ResizeArea::OnMousePressed(event);
  }

  void OnPaint(gfx::Canvas* canvas) override {
    gfx::Rect line = GetContentsBounds();
    line.ClampToCenteredSize(gfx::Size(1, kDividerLineHeight));
    canvas->FillRect(line, GetColorProvider()->GetColor(
                               kColorTabDividerFrameActive));
  }

 private:
  const raw_ptr<WorkspaceBar> bar_;
};

BEGIN_METADATA(WorkspaceDivider)
END_METADATA

}  // namespace

DEFINE_CLASS_ELEMENT_IDENTIFIER_VALUE(WorkspaceBar, kElementId);

// static
std::unique_ptr<WorkspaceBar> WorkspaceBar::MaybeCreate(
    BrowserWindowInterface* browser) {
  std::unique_ptr<WorkspaceButton> button =
      WorkspaceButton::MaybeCreate(browser);
  return button ? std::make_unique<WorkspaceBar>(browser, std::move(button))
                : nullptr;
}

WorkspaceBar::WorkspaceBar(BrowserWindowInterface* browser,
                           std::unique_ptr<WorkspaceButton> button)
    : browser_(browser),
      button_(AddChildView(std::move(button))),
      divider_(AddChildView(std::make_unique<WorkspaceDivider>(this))),
      width_(ClampWidth(browser->GetProfile()->GetPrefs()->GetInteger(
          kWorkspacesButtonWidthPref))) {
  SetProperty(views::kElementIdentifierKey, kElementId);
  pref_change_registrar_.Init(browser->GetProfile()->GetPrefs());
  pref_change_registrar_.Add(
      kWorkspacesButtonWidthPref,
      base::BindRepeating(&WorkspaceBar::OnWidthPrefChanged,
                          base::Unretained(this)));
}

WorkspaceBar::~WorkspaceBar() = default;

void WorkspaceBar::SetButtonInsets(const gfx::Insets& insets) {
  if (button_->GetInsets() != insets) {
    button_->SetBorder(views::CreateEmptyBorder(insets));
    divider_->SetBorder(views::CreateEmptyBorder(insets));
    PreferredSizeChanged();
  }
}

int WorkspaceBar::GetTabsStart() const {
  int start = GetPreferredSize().width() +
              GetLayoutConstant(LayoutConstant::kTabStripPadding);
  // Not mirrored for languages that are written from right to left.
  for (const views::View* view = this; view; view = view->parent()) {
    start += view->x();
  }
  return start;
}

void WorkspaceBar::ResetWidth() {
  browser_->GetProfile()->GetPrefs()->ClearPref(kWorkspacesButtonWidthPref);
}

gfx::Size WorkspaceBar::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  return gfx::Size(width_ + kDividerWidth,
                   button_->GetPreferredSize().height());
}

void WorkspaceBar::Layout(PassKey) {
  const int button_width = std::max(0, width() - kDividerWidth);
  button_->SetBounds(0, 0, button_width, height());
  divider_->SetBounds(button_width, 0, kDividerWidth, height());
}

void WorkspaceBar::AddedToWidget() {
  parent_observation_.Reset();
  parent_observation_.Observe(parent());
  UpdateToolbarSoon();
}

void WorkspaceBar::OnBoundsChanged(const gfx::Rect& previous_bounds) {
  UpdateToolbarSoon();
}

void WorkspaceBar::OnViewBoundsChanged(views::View* observed_view) {
  UpdateToolbarSoon();
}

void WorkspaceBar::OnViewIsDeleting(views::View* observed_view) {
  parent_observation_.Reset();
}

void WorkspaceBar::OnResize(int resize_amount, bool done_resizing) {
  if (!initial_width_) {
    initial_width_ = width_;
  }
  SetWidth(ClampWidth(*initial_width_ + resize_amount));
  if (done_resizing) {
    initial_width_.reset();
    browser_->GetProfile()->GetPrefs()->SetInteger(kWorkspacesButtonWidthPref,
                                                   width_);
  }
}

void WorkspaceBar::SetWidth(int width) {
  if (width_ != width) {
    width_ = width;
    PreferredSizeChanged();
    UpdateToolbar();
  }
}

void WorkspaceBar::OnWidthPrefChanged() {
  if (!initial_width_) {
    SetWidth(ClampWidth(browser_->GetProfile()->GetPrefs()->GetInteger(
        kWorkspacesButtonWidthPref)));
  }
}

void WorkspaceBar::UpdateToolbar() {
  if (!GetWidget()) {
    return;
  }
  const int tabs_start = GetTabsStart();
  if (tabs_start_ == tabs_start) {
    return;
  }
  tabs_start_ = tabs_start;
  views::View* const address_bar =
      views::ElementTrackerViews::GetInstance()->GetFirstMatchingView(
          kLocationBarElementId,
          views::ElementTrackerViews::GetContextForView(this));
  if (address_bar && address_bar->parent()) {
    address_bar->parent()->InvalidateLayout();
  }
}

void WorkspaceBar::UpdateToolbarSoon() {
  // This is usually called during a layout, which must not start another one.
  base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(&WorkspaceBar::UpdateToolbar,
                                weak_ptr_factory_.GetWeakPtr()));
}

BEGIN_METADATA(WorkspaceBar)
END_METADATA

void AlignAddressBarWithTabs(views::View* address_bar) {
  if (!address_bar || !address_bar->GetWidget()) {
    return;
  }
  const auto* const bar = views::AsViewClass<WorkspaceBar>(
      views::ElementTrackerViews::GetInstance()->GetFirstMatchingView(
          WorkspaceBar::kElementId,
          views::ElementTrackerViews::GetContextForView(address_bar)));
  if (!bar || !bar->IsDrawn()) {
    return;
  }

  int start = 0;
  for (const views::View* view = address_bar; view; view = view->parent()) {
    start += view->x();
  }
  const int inset = std::min(bar->GetTabsStart() - start,
                             address_bar->width() - kMinAddressBarWidth);
  if (inset > 0) {
    gfx::Rect bounds = address_bar->bounds();
    bounds.Inset(gfx::Insets::TLBR(0, inset, 0, 0));
    address_bar->SetBoundsRect(bounds);
  }
}

}  // namespace lithium
