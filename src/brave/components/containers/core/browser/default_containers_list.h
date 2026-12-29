// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#ifndef BRAVE_COMPONENTS_CONTAINERS_CORE_BROWSER_DEFAULT_CONTAINERS_LIST_H_
#define BRAVE_COMPONENTS_CONTAINERS_CORE_BROWSER_DEFAULT_CONTAINERS_LIST_H_

#include <array>
#include <vector>

#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "third_party/skia/include/core/SkColor.h"

namespace containers {

// The default containers have fixed ids to work correctly within the Sync
// chain. If a user renames/changes icon/color, the underlying id will remain
// the same on all devices even if the device is not Synced yet.
//
// DO NOT CHANGE THESE IDs, only deprecate and add new ones if necessary.
inline constexpr auto kDefaultContainerIds = std::to_array({
    "0053d88e-7b26-4bfa-9175-783e1bfcba97",
    "2c2777a1-80b3-4b26-b629-ae1aefd9f272",
    "cfc3ee90-a163-4bd0-99ff-f0a472dda804",
    "f5d49086-1a5f-42b0-83fa-58682e5b8ba5",
});

// The colors to choose from. They are dark enough for a white icon on top and
// light enough to stand out on a dark toolbar.
inline constexpr SkColor kContainerBlue = SkColorSetRGB(0x3B, 0x78, 0xE0);
inline constexpr SkColor kContainerRed = SkColorSetRGB(0xD6, 0x48, 0x40);
inline constexpr SkColor kContainerGreen = SkColorSetRGB(0x2F, 0x92, 0x5C);
inline constexpr SkColor kContainerPurple = SkColorSetRGB(0x88, 0x58, 0xD0);
inline constexpr SkColor kContainerOrange = SkColorSetRGB(0xD8, 0x73, 0x28);
inline constexpr SkColor kContainerCyan = SkColorSetRGB(0x1E, 0x90, 0x9E);
inline constexpr SkColor kContainerPink = SkColorSetRGB(0xCC, 0x4C, 0x8A);
inline constexpr SkColor kContainerYellow = SkColorSetRGB(0xB8, 0x8A, 0x14);

inline constexpr auto kContainerColors = std::to_array<SkColor>({
    kContainerBlue, kContainerRed, kContainerGreen, kContainerPurple,
    kContainerOrange, kContainerCyan, kContainerPink, kContainerYellow,
});

// Creates a list of default containers with localized names and icon
// background colors.
std::vector<mojom::ContainerPtr> CreateDefaultContainersList();

}  // namespace containers

#endif  // BRAVE_COMPONENTS_CONTAINERS_CORE_BROWSER_DEFAULT_CONTAINERS_LIST_H_
