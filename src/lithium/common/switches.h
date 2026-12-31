// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_COMMON_SWITCHES_H_
#define LITHIUM_COMMON_SWITCHES_H_

namespace lithium::switches {

// Passed to renderers: the secret that their fingerprint protection starts
// from, as hexadecimal digits. Without it the protection is off.
inline constexpr char kFingerprintSeed[] = "lithium-fingerprint-seed";

}  // namespace lithium::switches

#endif  // LITHIUM_COMMON_SWITCHES_H_
