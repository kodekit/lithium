// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/fixed_prefs.h"

#include "base/values.h"
#include "build/build_config.h"
#include "chrome/browser/indigo/indigo_prefs.h"
#include "chrome/common/pref_names.h"
#include "components/component_updater/pref_names.h"
#include "components/contextual_search/pref_names.h"
#include "components/domain_reliability/domain_reliability_prefs.h"
#include "components/embedder_support/pref_names.h"
#include "components/lens/lens_overlay_permission_utils.h"
#include "components/live_caption/pref_names.h"
#include "components/omnibox/browser/omnibox_pref_names.h"
#include "components/optimization_guide/core/feature_registry/feature_registration.h"
#include "components/optimization_guide/core/model_execution/on_device_prefs.h"
#include "components/password_manager/core/common/password_manager_pref_names.h"
#include "components/policy/core/common/policy_pref_names.h"
#include "components/prefs/value_map_pref_store.h"
#include "components/prefs/writeable_pref_store.h"
#include "components/safe_browsing/core/common/safe_browsing_prefs.h"
#include "components/signin/public/base/signin_pref_names.h"
#include "components/spellcheck/browser/pref_names.h"
#include "components/translate/core/browser/translate_pref_names.h"
#include "components/unified_consent/pref_names.h"

namespace lithium {

namespace {

constexpr const char* kOff[] = {
    // Search suggestions.
    prefs::kSearchSuggestEnabled,

    // Safe Browsing, and the check for leaked passwords.
    prefs::kSafeBrowsingEnabled,
    prefs::kSafeBrowsingEnhanced,
    prefs::kSafeBrowsingScoutReportingEnabled,
    password_manager::prefs::kPasswordLeakDetectionEnabled,

    // Services of Google.
    embedder_support::kAlternateErrorPagesEnabled,
    policy::policy_prefs::kFeedbackSurveysEnabled,
    prefs::kComponentUpdatesEnabled,
    prefs::kDNSInterceptionChecksEnabled,
    prefs::kLiveCaptionEnabled,
    prefs::kLiveTranslateEnabled,
    prefs::kNtpModulesVisible,
    prefs::kPromotionsEnabled,
    prefs::kSigninAllowed,
    prefs::kSigninAllowedOnNextStartup,
#if !BUILDFLAG(IS_MAC)
    // macOS checks the spelling by itself. The others need Google's
    // dictionaries.
    spellcheck::prefs::kSpellCheckEnable,
#endif
    spellcheck::prefs::kSpellCheckUseSpellingService,
    translate::prefs::kOfferTranslateEnabled,
    unified_consent::prefs::kUrlKeyedAnonymizedDataCollectionEnabled,

    // AI.
    policy::policy_prefs::kBuiltInAIAPIsEnabled,
    prefs::kLensDesktopNTPSearchEnabled,
    prefs::kLensRegionSearchEnabled,
    prefs::kNtpToolChipsVisible,
};

// The preferences behind the policy GenAiDefaultSettings, with the values that
// it sets to turn all of them off. See
// chrome/browser/policy/configuration_policy_handler_list_factory.cc.
struct IntegerPref {
  const char* name;
  int value;
};
constexpr IntegerPref kAiPrefs[] = {
    {contextual_search::kSearchContentSharingSettings, 1},
    {indigo::prefs::kIndigoPolicy, 2},
    {lens::prefs::kLensOverlaySettings, 1},
    {omnibox::kAIModeSettings, 1},
    {omnibox::kThirdPartyAiChatSettings, 1},
    {optimization_guide::prefs::
         kAutofillPredictionImprovementsEnterprisePolicyAllowed,
     2},
    {optimization_guide::prefs::kAutomatedPasswordChangeEnterprisePolicyAllowed,
     2},
    {optimization_guide::prefs::kComposeEnterprisePolicyAllowed, 2},
    {optimization_guide::prefs::kContextualTasksContextEnterprisePolicyAllowed,
     2},
    {optimization_guide::prefs::kFindAndFillWithGeminiSettings, 2},
    {optimization_guide::prefs::kGeminiSettings, 1},
    {optimization_guide::prefs::kHistorySearchEnterprisePolicyAllowed, 2},
    {optimization_guide::prefs::kProductSpecificationsEnterprisePolicyAllowed,
     2},
    {optimization_guide::prefs::kWallpaperSearchEnterprisePolicyAllowed, 2},
    {optimization_guide::model_execution::prefs::localstate::
         kGenAILocalFoundationalModelEnterprisePolicySettings,
     1},
    {prefs::kDevToolsGenAiSettings, 2},
    {prefs::kVoiceTypingSettings, 2},
};

}  // namespace

void ApplyFixedPrefs(ValueMapPrefStore& store) {
  for (const char* name : kOff) {
    store.SetValue(name, base::Value(false),
                   WriteablePrefStore::DEFAULT_PREF_WRITE_FLAGS);
  }
  store.SetValue(domain_reliability::prefs::kDomainReliabilityAllowedByPolicy,
                 base::Value(false),
                 WriteablePrefStore::DEFAULT_PREF_WRITE_FLAGS);
  for (const IntegerPref& pref : kAiPrefs) {
    store.SetValue(pref.name, base::Value(pref.value),
                   WriteablePrefStore::DEFAULT_PREF_WRITE_FLAGS);
  }
}

}  // namespace lithium
