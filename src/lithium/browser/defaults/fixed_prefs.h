// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_DEFAULTS_FIXED_PREFS_H_
#define LITHIUM_BROWSER_DEFAULTS_FIXED_PREFS_H_

class ValueMapPrefStore;

namespace lithium {

// Sets the preferences that always have the same value in Lithium: no search
// suggestions, no Safe Browsing, no AI, and no other services that send data
// to Google. `store` takes precedence over what the user or an extension
// chose, but not over the policies of an organization.
void ApplyFixedPrefs(ValueMapPrefStore& store);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_DEFAULTS_FIXED_PREFS_H_
