// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/default_prefs.h"

#include "base/values.h"
#include "chrome/browser/preloading/preloading_prefs.h"
#include "chrome/common/pref_names.h"
#include "components/content_settings/core/browser/cookie_settings.h"
#include "components/content_settings/core/common/pref_names.h"
#include "components/payments/core/payment_prefs.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/privacy_sandbox/privacy_sandbox_prefs.h"
#include "components/universal_optout/prefs.h"
#include "third_party/blink/public/common/peerconnection/webrtc_ip_handling_policy.h"

namespace lithium {

void SetDefaultPrefs(PrefRegistrySimple& registry) {
  // Cookies of other websites than the one in the address bar, also between
  // websites that say they belong together.
  registry.SetDefaultPrefValue(
      prefs::kCookieControlsMode,
      base::Value(static_cast<int>(
          content_settings::CookieControlsMode::kBlockThirdParty)));
  registry.SetDefaultPrefValue(
      prefs::kPrivacySandboxRelatedWebsiteSetsEnabled, base::Value(false));

  // Ask websites not to track, and not to sell or share data.
  registry.SetDefaultPrefValue(prefs::kEnableDoNotTrack, base::Value(true));
  registry.SetDefaultPrefValue(
      universal_optout::prefs::kUniversalOptOutEnabled, base::Value(true));

  // WebRTC tells websites no IP addresses. Calls use TCP.
  registry.SetDefaultPrefValue(
      prefs::kWebRTCIPHandlingPolicy,
      base::Value(blink::kWebRTCIPHandlingDisableNonProxiedUdp));
  registry.SetDefaultPrefValue(prefs::kWebRtcTextLogCollectionAllowed,
                               base::Value(false));

  // Warn before opening a public website without encryption.
  registry.SetDefaultPrefValue(prefs::kHttpsFirstBalancedMode,
                               base::Value(true));

  // Don't contact websites before the user opens them.
  registry.SetDefaultPrefValue(
      prefs::kNetworkPredictionOptions,
      base::Value(
          static_cast<int>(prefetch::NetworkPredictionOptions::kDisabled)));

  // Websites cannot find out whether payment methods are saved.
  registry.SetDefaultPrefValue(payments::kCanMakePaymentEnabled,
                               base::Value(false));
}

}  // namespace lithium
