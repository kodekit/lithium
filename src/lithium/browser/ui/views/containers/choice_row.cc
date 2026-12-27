// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/containers/choice_row.h"

#include <memory>
#include <utility>

#include "base/check_op.h"
#include "base/functional/bind.h"
#include "cc/paint/paint_flags.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/gfx/vector_icon_types.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/animation/ink_drop_host.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/focus/focus_manager.h"

namespace lithium {

namespace {

constexpr int kButtonSize = 28;
constexpr int kColorSize = 18;
constexpr int kIconSize = 18;
constexpr float kSelectionStroke = 2.0f;

// Any value works, as the buttons of different rows have different parents.
constexpr int kGroupId = 1;

}  // namespace

class ChoiceButton : public views::Button {
  METADATA_HEADER(ChoiceButton, views::Button)

 public:
  ChoiceButton(const ChoiceRow::Choice& choice, base::RepeatingClosure select)
      : views::Button(base::BindRepeating(&ChoiceButton::OnPressed,
                                          base::Unretained(this))),
        color_(choice.color),
        icon_(choice.icon),
        select_(std::move(select)) {
    SetGroup(kGroupId);
    SetTooltipText(choice.name);
    GetViewAccessibility().SetName(choice.name);
    GetViewAccessibility().SetRole(ax::mojom::Role::kRadioButton);
    GetViewAccessibility().SetCheckedState(ax::mojom::CheckedState::kFalse);
    SetInstallFocusRingOnFocus(true);
    views::InstallCircleHighlightPathGenerator(this);
    views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
  }
  ChoiceButton(const ChoiceButton&) = delete;
  ChoiceButton& operator=(const ChoiceButton&) = delete;
  ~ChoiceButton() override = default;

  void SetSelected(bool selected) {
    selected_ = selected;
    UpdateAccessibleCheckedState();
    SchedulePaint();
  }

  // views::Button:
  void UpdateAccessibleCheckedState() override {
    GetViewAccessibility().SetCheckedState(
        selected_ ? ax::mojom::CheckedState::kTrue
                  : ax::mojom::CheckedState::kFalse);
  }

  bool IsGroupFocusTraversable() const override {
    // Tab only stops at the selected button.
    return false;
  }

  views::View* GetSelectedViewForGroup(int group) override {
    return parent()->GetSelectedViewForGroup(group);
  }

  void OnFocus() override {
    views::Button::OnFocus();
    // Moving with the arrow keys selects, as with radio buttons.
    if (GetFocusManager()->focus_change_reason() ==
        views::FocusManager::FocusChangeReason::kFocusTraversal) {
      select_.Run();
    }
  }

  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(kButtonSize, kButtonSize);
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const ui::ColorProvider* const colors = GetColorProvider();
    const gfx::RectF bounds(GetLocalBounds());
    if (selected_ || GetState() == STATE_HOVERED) {
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setStyle(cc::PaintFlags::kStroke_Style);
      flags.setStrokeWidth(kSelectionStroke);
      flags.setColor(colors->GetColor(
          selected_ ? ui::kColorFocusableBorderFocused : ui::kColorSeparator));
      canvas->DrawCircle(bounds.CenterPoint(),
                         (kButtonSize - kSelectionStroke) / 2, flags);
    }
    if (color_) {
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setColor(*color_);
      canvas->DrawCircle(bounds.CenterPoint(), kColorSize / 2.0f, flags);
    }
    if (icon_) {
      canvas->Translate(gfx::Vector2d((kButtonSize - kIconSize) / 2,
                                      (kButtonSize - kIconSize) / 2));
      gfx::PaintVectorIcon(canvas, *icon_, kIconSize,
                           colors->GetColor(ui::kColorIcon));
    }
  }

 private:
  void OnPressed() {
    RequestFocus();
    select_.Run();
  }

  const std::optional<SkColor> color_;
  const raw_ptr<const gfx::VectorIcon> icon_;
  const base::RepeatingClosure select_;
  bool selected_ = false;
};

BEGIN_METADATA(ChoiceButton)
END_METADATA

ChoiceRow::ChoiceRow(const std::u16string& name,
                     const std::vector<Choice>& choices,
                     size_t selected)
    : selected_(selected) {
  CHECK_LT(selected, choices.size());
  GetViewAccessibility().SetRole(ax::mojom::Role::kRadioGroup);
  GetViewAccessibility().SetName(name);
  SetBetweenChildSpacing(4);
  for (const Choice& choice : choices) {
    buttons_.push_back(AddChildView(std::make_unique<ChoiceButton>(
        choice, base::BindRepeating(&ChoiceRow::Select, base::Unretained(this),
                                    buttons_.size()))));
  }
  buttons_[selected_]->SetSelected(true);
}

ChoiceRow::~ChoiceRow() = default;

views::View* ChoiceRow::GetSelectedViewForGroup(int group) {
  return buttons_[selected_];
}

void ChoiceRow::Select(size_t index) {
  if (index == selected_) {
    return;
  }
  buttons_[selected_]->SetSelected(false);
  selected_ = index;
  buttons_[selected_]->SetSelected(true);
}

BEGIN_METADATA(ChoiceRow)
END_METADATA

}  // namespace lithium
