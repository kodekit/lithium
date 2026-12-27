// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/views/containers/container_icon.h"

#include "brave/browser/ui/containers/containers_icon_generator.h"
#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "ui/base/resource/resource_scale_factor.h"

namespace lithium {

ui::ImageModel GetContainerIcon(const containers::mojom::Container& container) {
  return ui::ImageModel::FromImageSkia(containers::GenerateContainerIcon(
      container.id, container.icon, container.background_color,
      /*dip_size=*/20, /*dip_icon_size=*/14,
      ui::GetScaleForMaxSupportedResourceScaleFactor(),
      /*color_provider=*/nullptr));
}

}  // namespace lithium
