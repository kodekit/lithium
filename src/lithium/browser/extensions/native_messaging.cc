// Copyright 2027 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/extensions/native_messaging.h"

#include <vector>

#include "base/files/file_util.h"
#include "build/build_config.h"

#if BUILDFLAG(IS_MAC)
#include "base/base_paths.h"
#include "base/path_service.h"
#else
#include "base/environment.h"
#include "base/nix/xdg_util.h"
#endif

namespace lithium {

base::FilePath FindNativeMessagingManifestOfOtherBrowsers(
    const std::string& host_name,
    bool allow_user_level_hosts) {
  std::vector<base::FilePath> directories;
#if BUILDFLAG(IS_MAC)
  base::FilePath app_data;
  if (allow_user_level_hosts &&
      base::PathService::Get(base::DIR_APP_DATA, &app_data)) {
    directories.push_back(app_data.Append("Chromium/NativeMessagingHosts"));
    directories.push_back(
        app_data.Append("Google/Chrome/NativeMessagingHosts"));
  }
  directories.emplace_back("/Library/Google/Chrome/NativeMessagingHosts");
#else
  if (allow_user_level_hosts) {
    const auto environment = base::Environment::Create();
    const base::FilePath config = base::nix::GetXDGDirectory(
        environment.get(), base::nix::kXdgConfigHomeEnvVar,
        base::nix::kDotConfigDir);
    directories.push_back(config.Append("chromium/NativeMessagingHosts"));
    directories.push_back(config.Append("google-chrome/NativeMessagingHosts"));
  }
  directories.emplace_back("/etc/opt/chrome/native-messaging-hosts");
#endif

  for (const base::FilePath& directory : directories) {
    const base::FilePath path = directory.Append(host_name + ".json");
    if (base::PathExists(path)) {
      return path;
    }
  }
  return base::FilePath();
}

}  // namespace lithium
