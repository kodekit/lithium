// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/disabled_features.h"

#include <functional>

#include "chrome/browser/ui/webui/new_tab_page/composebox/variations/composebox_fieldtrial.h"
#include "chrome/common/chrome_features.h"
#include "components/lens/lens_features.h"
#include "components/network_time/network_time_tracker.h"
#include "components/omnibox/browser/aim_eligibility_service_features.h"
#include "components/optimization_guide/core/optimization_guide_features.h"
#include "components/search/ntp_features.h"
#include "components/skills/features.h"

namespace lithium {

std::vector<base::FeatureList::FeatureOverrideInfo> WithDisabledFeatures(
    std::vector<base::FeatureList::FeatureOverrideInfo> overrides) {
  const std::reference_wrapper<const base::Feature> disabled[] = {
      // Gemini, AI Mode and Google Lens.
      features::kGlic,
      features::kSkillsEnabled,
      lens::features::kLensOverlay,
      lens::features::kLensStandalone,
      omnibox::kAimEnabled,

      // The new tab page: AI in the search box, suggestions below it, and the
      // bar with Google's apps.
      ntp_composebox::kNtpComposebox,
      ntp_features::kNtpMiddleSlotPromo,
      ntp_features::kNtpNextFeatures,
      ntp_features::kNtpOneGoogleBar,
      ntp_realbox::kNtpRealboxNext,

      // Hints and models from Google's servers.
      optimization_guide::features::kOptimizationHints,
      optimization_guide::features::kOptimizationTargetPrediction,

      // The time from Google's servers.
      network_time::kNetworkTimeServiceQuerying,
  };
  for (const auto& feature : disabled) {
    overrides.emplace_back(feature,
                           base::FeatureList::OVERRIDE_DISABLE_FEATURE);
  }
  return overrides;
}

}  // namespace lithium
