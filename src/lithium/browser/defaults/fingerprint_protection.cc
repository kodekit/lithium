// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/fingerprint_protection.h"

#include <array>
#include <cstdint>
#include <string>

#include "base/command_line.h"
#include "base/containers/span.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/render_process_host.h"
#include "content/public/browser/storage_partition.h"
#include "content/public/browser/storage_partition_config.h"
#include "crypto/hmac.h"
#include "crypto/random.h"
#include "lithium/common/switches.h"

namespace lithium {

BASE_FEATURE(kFingerprintProtection, base::FEATURE_ENABLED_BY_DEFAULT);

void AppendFingerprintSeed(base::CommandLine& command_line,
                           content::RenderProcessHost& process) {
  if (!base::FeatureList::IsEnabled(kFingerprintProtection)) {
    return;
  }

  static const std::array<uint8_t, 32> secret = [] {
    std::array<uint8_t, 32> bytes;
    crypto::RandBytes(bytes);
    return bytes;
  }();

  const content::StoragePartitionConfig& partition =
      process.GetStoragePartition()->GetConfig();
  const std::string storage = base::StrCat(
      {process.GetBrowserContext()->UniqueId(), "\n",
       partition.partition_domain(), "\n", partition.partition_name()});
  command_line.AppendSwitchASCII(
      switches::kFingerprintSeed,
      base::HexEncode(
          crypto::hmac::SignSha256(secret, base::as_byte_span(storage))));
}

}  // namespace lithium
