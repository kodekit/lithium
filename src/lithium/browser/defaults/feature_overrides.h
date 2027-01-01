// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_DEFAULTS_FEATURE_OVERRIDES_H_
#define LITHIUM_BROWSER_DEFAULTS_FEATURE_OVERRIDES_H_

#include <vector>

#include "base/feature_list.h"

namespace lithium {

// Adds the features that Lithium turns off (AI and services of Google) or on
// (privacy) to `overrides`. chrome://flags and the command line take precedence.
std::vector<base::FeatureList::FeatureOverrideInfo> WithLithiumFeatures(
    std::vector<base::FeatureList::FeatureOverrideInfo> overrides);

// Turns off the updates of components from Google's servers for this run, as
// --disable-component-update does. Call this before anything uses them.
void DisableComponentUpdates();

}  // namespace lithium

#endif  // LITHIUM_BROWSER_DEFAULTS_FEATURE_OVERRIDES_H_
