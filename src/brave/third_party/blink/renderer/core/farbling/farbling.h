// Copyright (c) 2020 The Brave Authors. All rights reserved.
// Copyright (c) 2026 The Lithium Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#ifndef BRAVE_THIRD_PARTY_BLINK_RENDERER_CORE_FARBLING_FARBLING_H_
#define BRAVE_THIRD_PARTY_BLINK_RENDERER_CORE_FARBLING_FARBLING_H_

#include "base/containers/span.h"
#include "third_party/blink/renderer/core/core_export.h"
#include "third_party/skia/include/core/SkPixmap.h"

namespace blink {
class ExecutionContext;
}

// Protection against fingerprinting by small, random changes ("farbling"),
// after Brave's BraveSessionCache at its standard level. The changes depend on
// the site in the address bar. They stay the same until the browser, or the
// container, is another one, so asking again doesn't reveal the true value.
namespace brave {

// Whether the protection applies to `context`, which is so for web pages and
// their workers. The functions below do nothing where it doesn't.
CORE_EXPORT bool IsFarblingEnabled(blink::ExecutionContext* context);

// Changes the lowest bit of a few color values. `pixmap` must be writable and
// not be shared with the canvas.
CORE_EXPORT void FarblePixels(blink::ExecutionContext* context,
                              const SkPixmap& pixmap);

// Changes the volume by less than 0.1 %.
CORE_EXPORT void FarbleAudio(blink::ExecutionContext* context,
                             base::span<float> samples);

// Return a value from 4 up to the true one.
CORE_EXPORT unsigned FarbleProcessorCount(blink::ExecutionContext* context,
                                          unsigned count);
CORE_EXPORT float FarbleDeviceMemory(blink::ExecutionContext* context,
                                     float gigabytes);

}  // namespace brave

#endif  // BRAVE_THIRD_PARTY_BLINK_RENDERER_CORE_FARBLING_FARBLING_H_
