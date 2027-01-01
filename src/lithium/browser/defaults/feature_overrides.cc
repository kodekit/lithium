// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/feature_overrides.h"

#include <functional>

#include "base/command_line.h"
#include "chrome/browser/ui/webui/new_tab_page/composebox/variations/composebox_fieldtrial.h"
#include "chrome/common/chrome_features.h"
#include "chrome/common/chrome_switches.h"
#include "components/autofill/core/common/autofill_debug_features.h"
#include "components/lens/lens_features.h"
#include "components/network_time/network_time_tracker.h"
#include "components/omnibox/browser/aim_eligibility_service_features.h"
#include "components/optimization_guide/core/optimization_guide_features.h"
#include "components/search/ntp_features.h"
#include "components/skills/features.h"
#include "components/universal_optout/features.h"
#include "content/public/common/content_features.h"
#include "services/network/public/cpp/features.h"
#include "third_party/blink/public/common/features.h"
#include "ui/accessibility/accessibility_features.h"

namespace lithium {

std::vector<base::FeatureList::FeatureOverrideInfo> WithLithiumFeatures(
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

      // Descriptions of the forms on web pages, sent to Google's servers.
      autofill::features::debug::kAutofillServerCommunication,

      // The browser's own prompt for signing in to websites with Google.
      features::kFedCm,

      // The suggestion of reading mode in the address bar. The patch
      // reading-mode.patch removes the rest.
      features::kReadAnythingOmniboxChip,

      // The time from Google's servers.
      network_time::kNetworkTimeServiceQuerying,
  };
  for (const auto& feature : disabled) {
    overrides.emplace_back(feature,
                           base::FeatureList::OVERRIDE_DISABLE_FEATURE);
  }

  const std::reference_wrapper<const base::Feature> enabled[] = {
      // Global Privacy Control, and its setting.
      blink::features::kGlobalPrivacyControlApi,
      universal_optout::features::kUniversalOptOutSettings,

      // Websites need permission to reach devices on the local network through
      // WebRTC, too.
      network::features::kLocalNetworkAccessChecksWebRTC,
  };
  for (const auto& feature : enabled) {
    overrides.emplace_back(feature,
                           base::FeatureList::OVERRIDE_ENABLE_FEATURE);
  }
  return overrides;
}

void DisableComponentUpdates() {
  base::CommandLine::ForCurrentProcess()->AppendSwitch(
      switches::kDisableComponentUpdate);
}

}  // namespace lithium
