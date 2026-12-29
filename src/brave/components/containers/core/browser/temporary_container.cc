// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/containers/core/browser/temporary_container.h"

#include <array>
#include <optional>
#include <string>

#include "base/check.h"
#include "base/rand_util.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/uuid.h"
#include "brave/components/containers/core/browser/default_containers_list.h"
#include "brave/components/containers/core/mojom/containers.mojom-shared.h"
#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "third_party/skia/include/core/SkColor.h"

namespace containers {
namespace {

// The number tells temporary containers apart.
std::string GenerateTemporaryContainerName() {
  return base::StrCat(
      {"Temporary ", base::NumberToString(base::RandIntInclusive(1000, 9999))});
}

// Picks a random container icon from the available icons.
mojom::Icon PickTemporaryContainerIcon() {
  static constexpr auto kIconIds = std::to_array({
      mojom::Icon::kPersonal,
      mojom::Icon::kWork,
      mojom::Icon::kShopping,
      mojom::Icon::kSocial,
      mojom::Icon::kEvents,
      mojom::Icon::kBanking,
      mojom::Icon::kStar,
      mojom::Icon::kTravel,
      mojom::Icon::kSchool,
      mojom::Icon::kPrivate,
      mojom::Icon::kMessaging,
  });
  return base::RandomChoice(kIconIds);
}

// Picks a random container background color from the available colors.
SkColor PickTemporaryContainerBackground() {
  return base::RandomChoice(kContainerColors);
}

}  // namespace

bool IsTemporaryContainerId(std::string_view container_id) {
  // Temporary container ids are prefixed with "t-" and should have the actual
  // id after the prefix.
  return container_id.size() > kTemporaryContainerIdPrefix.size() &&
         container_id.starts_with(kTemporaryContainerIdPrefix);
}

mojom::ContainerPtr CreateTemporaryContainer(
    std::optional<std::string_view> name) {
  return mojom::Container::New(
      base::StrCat({kTemporaryContainerIdPrefix,
                    base::Uuid::GenerateRandomV4().AsLowercaseString()}),
      name ? std::string(*name) : GenerateTemporaryContainerName(),
      PickTemporaryContainerIcon(), PickTemporaryContainerBackground());
}

}  // namespace containers
