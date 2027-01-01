// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_DEFAULTS_DEFAULT_PREFS_H_
#define LITHIUM_BROWSER_DEFAULTS_DEFAULT_PREFS_H_

class PrefRegistrySimple;

namespace lithium {

// Gives privacy and security settings a stricter default. Unlike the fixed
// preferences, the user can change them in the settings. Has to run after all
// preferences of a profile are registered.
void SetDefaultPrefs(PrefRegistrySimple& registry);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_DEFAULTS_DEFAULT_PREFS_H_
