// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CHOICE_ROW_H_
#define LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CHOICE_ROW_H_

#include <optional>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/layout/box_layout_view.h"

namespace gfx {
struct VectorIcon;
}  // namespace gfx

namespace lithium {

class ChoiceButton;

// A row of small round buttons of which exactly one is selected. Works like a
// group of radio buttons: Tab moves to the selected one and the arrow keys
// change the selection.
class ChoiceRow : public views::BoxLayoutView {
  METADATA_HEADER(ChoiceRow, views::BoxLayoutView)

 public:
  struct Choice {
    // Shown as tooltip and read by screen readers.
    std::u16string name;
    // Set for a color choice.
    std::optional<SkColor> color;
    // Set for an icon choice.
    raw_ptr<const gfx::VectorIcon> icon = nullptr;
  };

  ChoiceRow(const std::u16string& name,
            const std::vector<Choice>& choices,
            size_t selected);
  ChoiceRow(const ChoiceRow&) = delete;
  ChoiceRow& operator=(const ChoiceRow&) = delete;
  ~ChoiceRow() override;

  size_t selected() const { return selected_; }

  // views::View:
  views::View* GetSelectedViewForGroup(int group) override;

 private:
  void Select(size_t index);

  std::vector<raw_ptr<ChoiceButton, VectorExperimental>> buttons_;
  size_t selected_;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CHOICE_ROW_H_
