// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_COLOR_LITHIUM_COLOR_MIXER_H_
#define LITHIUM_BROWSER_UI_COLOR_LITHIUM_COLOR_MIXER_H_

#include "ui/color/color_provider_key.h"

namespace ui {
class ColorProvider;
}

namespace lithium {

// Gives the tab strip and the toolbar one color. The active tab and the address
// bar are blocks in a slightly stronger shade of it.
void AddColorMixer(ui::ColorProvider* provider,
                   const ui::ColorProviderKey& key);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_COLOR_LITHIUM_COLOR_MIXER_H_
