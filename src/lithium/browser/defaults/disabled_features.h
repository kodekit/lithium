// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_DEFAULTS_DISABLED_FEATURES_H_
#define LITHIUM_BROWSER_DEFAULTS_DISABLED_FEATURES_H_

#include <vector>

#include "base/feature_list.h"

namespace lithium {

// Adds the features that are off in Lithium to `overrides`: AI, and services
// of Google. chrome://flags and the command line take precedence.
std::vector<base::FeatureList::FeatureOverrideInfo> WithDisabledFeatures(
    std::vector<base::FeatureList::FeatureOverrideInfo> overrides);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_DEFAULTS_DISABLED_FEATURES_H_
