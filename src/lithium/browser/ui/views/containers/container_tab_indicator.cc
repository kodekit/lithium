// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/containers/container_tab_indicator.h"

#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "cc/paint/paint_flags.h"
#include "lithium/browser/ui/containers/container_util.h"
#include "third_party/skia/include/core/SkPath.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/scoped_canvas.h"

namespace lithium {

namespace {

constexpr float kThickness = 2.0f;

}  // namespace

void PaintContainerTabIndicator(gfx::Canvas* canvas,
                                const SkPath& tab_shape,
                                ContainerIndicatorEdge edge,
                                content::WebContents* contents) {
  const containers::mojom::ContainerPtr container = GetContainer(contents);
  if (!container) {
    return;
  }
  gfx::RectF line = gfx::SkRectToRectF(tab_shape.getBounds());
  if (edge == ContainerIndicatorEdge::kTop) {
    line.set_height(kThickness);
  } else {
    line.set_width(kThickness);
  }
  gfx::ScopedCanvas scoped_canvas(canvas);
  canvas->ClipPath(tab_shape, /*do_anti_alias=*/true);
  cc::PaintFlags flags;
  flags.setStyle(cc::PaintFlags::kFill_Style);
  flags.setColor(container->background_color);
  canvas->DrawRect(line, flags);
}

}  // namespace lithium
