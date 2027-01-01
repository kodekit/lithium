// Copyright 2027 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_EXTENSIONS_NATIVE_MESSAGING_H_
#define LITHIUM_BROWSER_EXTENSIONS_NATIVE_MESSAGING_H_

#include <string>

#include "base/files/file_path.h"

namespace lithium {

// Apps such as KeePassXC register the program that an extension may talk to in
// the directories of the browsers they know, and they don't know Lithium. Looks
// for the manifest of `host_name` where they put it for Chromium and Chrome.
// Returns an empty path if there is none. The manifest itself names the
// extensions that may use it.
base::FilePath FindNativeMessagingManifestOfOtherBrowsers(
    const std::string& host_name,
    bool allow_user_level_hosts);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_EXTENSIONS_NATIVE_MESSAGING_H_
