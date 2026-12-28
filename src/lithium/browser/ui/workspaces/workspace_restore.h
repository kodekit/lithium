// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_RESTORE_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_RESTORE_H_

#include <map>
#include <string>

#include "base/auto_reset.h"
#include "content/public/browser/web_contents_user_data.h"

namespace content {
class WebContents;
}  // namespace content

namespace tabs {
class TabInterface;
}  // namespace tabs

namespace lithium {

// The key of the workspace id in the extra data that Chromium's session and
// tab restore keep for every tab.
inline constexpr char kWorkspaceExtraDataKey[] = "lithium_workspace";

// Adds the workspace of `tab` to the data kept for a closed tab.
void AddWorkspaceExtraData(const tabs::TabInterface* tab,
                           std::map<std::string, std::string>& extra_data);

// Remembers the workspace of a tab that is being restored until the
// WorkspaceController of its window sees the tab.
void SetWorkspaceFromExtraData(
    content::WebContents* contents,
    const std::map<std::string, std::string>& extra_data,
    bool from_session_restore);

// While one of these exists, restored tabs are part of a whole window that is
// being restored, so they may bring their workspace back.
class ScopedWindowRestore {
 public:
  explicit ScopedWindowRestore(bool restoring_window);
  ScopedWindowRestore(const ScopedWindowRestore&) = delete;
  ScopedWindowRestore& operator=(const ScopedWindowRestore&) = delete;
  ~ScopedWindowRestore();

  static bool IsActive();

 private:
  const base::AutoReset<bool> resetter_;
};

// The workspace a restored tab was in.
class RestoredWorkspace
    : public content::WebContentsUserData<RestoredWorkspace> {
 public:
  RestoredWorkspace(const RestoredWorkspace&) = delete;
  RestoredWorkspace& operator=(const RestoredWorkspace&) = delete;
  ~RestoredWorkspace() override;

  const std::string& id() const { return id_; }

  // Whether the tab comes back with its window or session, rather than alone.
  bool with_window() const { return with_window_; }

 private:
  friend class content::WebContentsUserData<RestoredWorkspace>;
  RestoredWorkspace(content::WebContents* contents,
                    std::string id,
                    bool with_window);

  const std::string id_;
  const bool with_window_;

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_RESTORE_H_
