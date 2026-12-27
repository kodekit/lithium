// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_ICON_H_
#define LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_ICON_H_

#include "brave/components/containers/core/mojom/containers.mojom-forward.h"
#include "ui/base/models/image_model.h"

namespace lithium {

// The icon of `container` in white on a disc of its color.
ui::ImageModel GetContainerIcon(const containers::mojom::Container& container);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_VIEWS_CONTAINERS_CONTAINER_ICON_H_
