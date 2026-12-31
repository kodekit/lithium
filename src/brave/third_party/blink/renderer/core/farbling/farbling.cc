// Copyright (c) 2020 The Brave Authors. All rights reserved.
// Copyright (c) 2026 The Lithium Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/third_party/blink/renderer/core/farbling/farbling.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "base/command_line.h"
#include "base/no_destructor.h"
#include "base/numerics/byte_conversions.h"
#include "base/strings/string_number_conversions.h"
#include "crypto/hmac.h"
#include "lithium/common/switches.h"
#include "third_party/blink/renderer/core/execution_context/execution_context.h"
#include "third_party/blink/renderer/core/frame/local_dom_window.h"
#include "third_party/blink/renderer/core/workers/worker_global_scope.h"
#include "third_party/blink/renderer/platform/network/blink_schemeful_site.h"
#include "third_party/blink/renderer/platform/storage/blink_storage_key.h"
#include "third_party/blink/renderer/platform/weborigin/security_origin.h"
#include "third_party/blink/renderer/platform/wtf/casting.h"
#include "ui/gfx/skia_span_util.h"
#include "v8/include/v8-context.h"
#include "v8/include/v8-isolate.h"

namespace brave {

namespace {

using Token = std::array<uint8_t, 32>;

const std::vector<uint8_t>& GetSeed() {
  static const base::NoDestructor<std::vector<uint8_t>> seed([] {
    std::vector<uint8_t> bytes;
    base::HexStringToBytes(
        base::CommandLine::ForCurrentProcess()->GetSwitchValueASCII(
            lithium::switches::kFingerprintSeed),
        &bytes);
    return bytes;
  }());
  return *seed;
}

// The site in the address bar, also for frames and workers of other sites.
blink::BlinkSchemefulSite GetTopLevelSite(blink::ExecutionContext& context) {
  if (auto* window = blink::DynamicTo<blink::LocalDOMWindow>(context)) {
    return window->GetStorageKey().GetTopLevelSite();
  }
  if (auto* worker = blink::DynamicTo<blink::WorkerGlobalScope>(context)) {
    if (const auto* origin = worker->top_level_frame_security_origin()) {
      return blink::BlinkSchemefulSite(origin->IsolatedCopy());
    }
  }
  return blink::BlinkSchemefulSite(
      context.GetSecurityOrigin()->IsolatedCopy());
}

// Returns nothing where the protection doesn't apply.
std::optional<Token> GetToken(blink::ExecutionContext* context) {
  if (!context) {
    // The canvas is in a document without a window. Ask for the script that is
    // using it.
    v8::Isolate* const isolate = v8::Isolate::TryGetCurrent();
    if (isolate && isolate->InContext()) {
      context = blink::ToExecutionContext(isolate->GetCurrentContext());
    }
  }
  if (!context || GetSeed().empty()) {
    return std::nullopt;
  }
  // Leave the browser's own pages, extensions and local files alone.
  const blink::String protocol = context->GetSecurityOrigin()
                                     ->GetOriginOrPrecursorOriginIfOpaque()
                                     ->Protocol();
  if (protocol != "http" && protocol != "https") {
    return std::nullopt;
  }
  const std::string site = GetTopLevelSite(*context).Serialize().Utf8();
  return crypto::hmac::SignSha256(GetSeed(), base::as_byte_span(site));
}

// A number that depends on the site and on `purpose`.
std::optional<uint64_t> GetNumber(blink::ExecutionContext* context,
                                  uint8_t purpose) {
  const std::optional<Token> token = GetToken(context);
  if (!token) {
    return std::nullopt;
  }
  return base::U64FromNativeEndian(
      base::span(crypto::hmac::SignSha256(*token, base::span_from_ref(purpose)))
          .first<8u>());
}

uint64_t NextRandom(uint64_t v) {
  constexpr uint64_t kZero = 0;
  return (v >> 1) | (((v << 62) ^ (v << 61)) & (~(~kZero << 63) << 62));
}

}  // namespace

bool IsFarblingEnabled(blink::ExecutionContext* context) {
  return GetToken(context).has_value();
}

void FarblePixels(blink::ExecutionContext* context, const SkPixmap& pixmap) {
  const std::optional<Token> token = GetToken(context);
  if (!token) {
    return;
  }

  // The formats that a page can get: 8 bits, half floats or floats for each of
  // four channels.
  const size_t pixel_size = pixmap.info().bytesPerPixel();
  if (pixel_size != 4 && pixel_size != 8 && pixel_size != 16) {
    return;
  }
  const size_t channel_size = pixel_size / 4;
  base::span<uint8_t> data = gfx::SkPixmapToWritableSpan(pixmap);
  const size_t pixel_count = data.size() / pixel_size;
  if (!pixel_count) {
    return;
  }

  // The content decides about the places, so that several different images
  // can't be used to find them.
  const Token key = crypto::hmac::SignSha256(*token, data);
  uint64_t v = base::U64FromNativeEndian(base::span(key).first<8u>());
  for (const uint8_t bits : key) {
    for (int i = 0; i < 16; ++i) {
      base::span<uint8_t> pixel =
          data.subspan(pixel_size * (v % pixel_count), pixel_size);
      // Empty areas stay empty, because pages check for that.
      if (std::ranges::any_of(pixel, [](uint8_t byte) { return byte != 0; })) {
        // The first byte of a channel is its lowest one.
        pixel[channel_size * (v % 3)] ^= (bits >> (i % 8)) & 1;
      }
      v = NextRandom(v);
    }
  }
}

void FarbleAudio(blink::ExecutionContext* context, base::span<float> samples) {
  const std::optional<uint64_t> number = GetNumber(context, 'a');
  if (!number) {
    return;
  }
  const double factor =
      0.999 + static_cast<double>(*number) /
                  static_cast<double>(std::numeric_limits<uint64_t>::max()) /
                  1000;
  for (float& sample : samples) {
    sample *= factor;
  }
}

unsigned FarbleProcessorCount(blink::ExecutionContext* context,
                              unsigned count) {
  constexpr unsigned kMin = 4;
  const std::optional<uint64_t> number = GetNumber(context, 'p');
  if (!number || count <= kMin) {
    return count;
  }
  return kMin + *number % (count + 1 - kMin);
}

float FarbleDeviceMemory(blink::ExecutionContext* context, float gigabytes) {
  constexpr std::array<float, 4> kValues = {4, 8, 16, 32};
  const std::optional<uint64_t> number = GetNumber(context, 'm');
  const size_t count =
      std::ranges::upper_bound(kValues, gigabytes) - kValues.begin();
  if (!number || !count) {
    return gigabytes;
  }
  return base::span(kValues)[*number % count];
}

}  // namespace brave
