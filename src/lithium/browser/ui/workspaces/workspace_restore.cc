// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_restore.h"

#include <utility>

#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "lithium/browser/ui/workspaces/workspace_tab_state.h"

namespace lithium {

namespace {

bool g_restoring_window = false;

}  // namespace

void AddWorkspaceExtraData(const tabs::TabInterface* tab,
                           std::map<std::string, std::string>& extra_data) {
  if (const std::string& id = GetWorkspaceId(tab); !id.empty()) {
    extra_data[kWorkspaceExtraDataKey] = id;
  }
}

void SetWorkspaceFromExtraData(
    content::WebContents* contents,
    const std::map<std::string, std::string>& extra_data,
    bool from_session_restore) {
  const auto it = extra_data.find(kWorkspaceExtraDataKey);
  RestoredWorkspace::CreateForWebContents(
      contents, it == extra_data.end() ? std::string() : it->second,
      from_session_restore || ScopedWindowRestore::IsActive());
}

ScopedWindowRestore::ScopedWindowRestore(bool restoring_window)
    : resetter_(&g_restoring_window, restoring_window) {}

ScopedWindowRestore::~ScopedWindowRestore() = default;

// static
bool ScopedWindowRestore::IsActive() {
  return g_restoring_window;
}

RestoredWorkspace::RestoredWorkspace(content::WebContents* contents,
                                     std::string id,
                                     bool with_window)
    : content::WebContentsUserData<RestoredWorkspace>(*contents),
      id_(std::move(id)),
      with_window_(with_window) {}

RestoredWorkspace::~RestoredWorkspace() = default;

WEB_CONTENTS_USER_DATA_KEY_IMPL(RestoredWorkspace);

}  // namespace lithium
