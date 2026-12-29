// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/color/lithium_color_mixer.h"

#include "chrome/browser/ui/color/chrome_color_id.h"
#include "ui/color/color_id.h"
#include "ui/color/color_mixer.h"
#include "ui/color/color_provider.h"
#include "ui/color/color_recipe.h"
#include "ui/color/color_transform.h"
#include "ui/color/system_theme.h"

namespace lithium {

namespace {

// How much of the text color each shade contains.
constexpr SkAlpha kHover = 0x0A;
constexpr SkAlpha kSelected = 0x0F;
constexpr SkAlpha kBlock = 0x17;
constexpr SkAlpha kBlockHover = 0x20;
constexpr SkAlpha kLine = 0x1C;
constexpr SkAlpha kDivider = 0x38;
constexpr SkAlpha kInactiveText = 0xC0;

// Mixing with the text color makes light toolbars darker and dark ones lighter,
// also with the colors of a GTK or Qt theme.
ui::ColorTransform Shade(SkAlpha alpha) {
  return ui::AlphaBlend({kColorToolbarText}, {kColorToolbar}, alpha);
}

}  // namespace

void AddColorMixer(ui::ColorProvider* provider,
                   const ui::ColorProviderKey& key) {
  // Installed themes and high contrast have reasons for their colors. The theme
  // of the desktop (GTK or Qt) is also a custom theme, but only its toolbar
  // colors are needed.
  const bool desktop_theme = key.system_theme != ui::SystemTheme::kDefault;
  if ((key.custom_theme && !desktop_theme) ||
      key.contrast_mode == ui::ColorProviderKey::ContrastMode::kHigh) {
    return;
  }
  // The colors of GTK and Qt are added after those of Chromium. This one has to
  // come after them all.
  ui::ColorMixer& mixer = provider->AddPostprocessingMixer();

  mixer[ui::kColorFrameActive] = {kColorToolbar};
  mixer[ui::kColorFrameInactive] = {kColorToolbar};
  mixer[kColorToolbarTopSeparatorFrameActive] = {kColorToolbar};
  mixer[kColorToolbarTopSeparatorFrameInactive] = {kColorToolbar};
  mixer[kColorToolbarContentAreaSeparator] = Shade(kLine);

  mixer[kColorTabBackgroundActiveFrameActive] = Shade(kBlock);
  mixer[kColorTabBackgroundActiveFrameInactive] = Shade(kBlock);
  mixer[kColorTabBackgroundInactiveFrameActive] = {kColorToolbar};
  mixer[kColorTabBackgroundInactiveFrameInactive] = {kColorToolbar};
  mixer[kColorTabBackgroundInactiveHoverFrameActive] = Shade(kHover);
  mixer[kColorTabBackgroundInactiveHoverFrameInactive] = Shade(kHover);
  mixer[kColorTabBackgroundSelectedFrameActive] = Shade(kSelected);
  mixer[kColorTabBackgroundSelectedFrameInactive] = Shade(kSelected);
  mixer[kColorTabBackgroundSelectedHoverFrameActive] = Shade(kBlock);
  mixer[kColorTabBackgroundSelectedHoverFrameInactive] = Shade(kBlock);
  if (desktop_theme) {
    // These were chosen to be readable on the title bar of the desktop.
    mixer[kColorTabForegroundInactiveFrameActive] = Shade(kInactiveText);
    mixer[kColorTabForegroundInactiveFrameInactive] = Shade(kInactiveText);
  }
  mixer[kColorTabDividerFrameActive] = Shade(kDivider);
  mixer[kColorTabDividerFrameInactive] = Shade(kDivider);
  mixer[kColorNewTabButtonBackgroundFrameActive] = {kColorToolbar};
  mixer[kColorNewTabButtonBackgroundFrameInactive] = {kColorToolbar};
  mixer[kColorNewTabButtonCRBackgroundFrameActive] = {kColorToolbar};
  mixer[kColorNewTabButtonCRBackgroundFrameInactive] = {kColorToolbar};

  mixer[kColorToolbarBackgroundSubtleEmphasis] = Shade(kBlock);
  mixer[kColorToolbarBackgroundSubtleEmphasisHovered] = Shade(kBlockHover);
  mixer[kColorLocationBarBackground] = Shade(kBlock);
  mixer[kColorLocationBarBackgroundHovered] = Shade(kBlockHover);
}

}  // namespace lithium
