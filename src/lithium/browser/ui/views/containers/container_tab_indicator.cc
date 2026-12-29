// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/containers/container_tab_indicator.h"

#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "cc/paint/paint_flags.h"
#include "lithium/browser/ui/containers/container_util.h"
#include "third_party/skia/include/core/SkPath.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets_f.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/skia_conversions.h"

namespace lithium {

namespace {

constexpr float kThickness = 2.0f;
constexpr float kEndInset = 6.0f;

}  // namespace

void PaintContainerTabIndicator(gfx::Canvas* canvas,
                                const SkPath& tab_shape,
                                ContainerIndicatorEdge edge,
                                content::WebContents* contents) {
  const containers::mojom::ContainerPtr container = GetContainer(contents);
  if (!container) {
    return;
  }
  // A bar along the edge that ends before the rounded corners of the tab.
  gfx::RectF line = gfx::SkRectToRectF(tab_shape.getBounds());
  if (edge == ContainerIndicatorEdge::kTop) {
    line.Inset(gfx::InsetsF::VH(0, kEndInset));
    line.set_height(kThickness);
  } else {
    line.Inset(gfx::InsetsF::VH(kEndInset, 0));
    line.set_width(kThickness);
  }
  if (line.IsEmpty()) {
    return;
  }
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setStyle(cc::PaintFlags::kFill_Style);
  flags.setColor(container->background_color);
  canvas->DrawRoundRect(line, kThickness / 2, flags);
}

}  // namespace lithium
