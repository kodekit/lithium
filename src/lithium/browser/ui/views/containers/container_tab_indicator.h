// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_TAB_INDICATOR_H_
#define LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_TAB_INDICATOR_H_

class SkPath;

namespace content {
class WebContents;
}  // namespace content

namespace gfx {
class Canvas;
}  // namespace gfx

namespace lithium {

enum class ContainerIndicatorEdge {
  // Horizontal tab strip.
  kTop,
  // Vertical tab strip.
  kLeft,
};

// Marks the tab of `contents` with a line in the color of its container. Does
// nothing for tabs outside of containers. `tab_shape` is the outline of the
// tab in DIPs, in the coordinates of `canvas`.
void PaintContainerTabIndicator(gfx::Canvas* canvas,
                                const SkPath& tab_shape,
                                ContainerIndicatorEdge edge,
                                content::WebContents* contents);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_TAB_INDICATOR_H_
