// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_DEFAULTS_FINGERPRINT_PROTECTION_H_
#define LITHIUM_BROWSER_DEFAULTS_FINGERPRINT_PROTECTION_H_

#include "base/feature_list.h"

namespace base {
class CommandLine;
}

namespace content {
class RenderProcessHost;
}

namespace lithium {

// Gives every website slightly different answers to the questions that are
// used to recognize a device. In chrome://flags as "Fingerprint protection".
BASE_DECLARE_FEATURE(kFingerprintProtection);

// Hands the renderer the secret that its answers depend on. It differs between
// profiles, containers and runs of the browser.
void AppendFingerprintSeed(base::CommandLine& command_line,
                           content::RenderProcessHost& process);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_DEFAULTS_FINGERPRINT_PROTECTION_H_
