// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_prefs.h"

#include "base/values.h"
#include "components/prefs/pref_service.h"

namespace lithium {

base::flat_set<std::string> GetSavedContainerIds(const PrefService* prefs) {
  base::flat_set<std::string> ids;
  for (const base::Value& value : prefs->GetList(kWorkspacesPref)) {
    const base::DictValue* const entry = value.GetIfDict();
    const base::ListValue* const list =
        entry ? entry->FindList(kWorkspaceContainersKey) : nullptr;
    if (!list) {
      continue;
    }
    for (const base::Value& id : *list) {
      if (id.is_string()) {
        ids.insert(id.GetString());
      }
    }
  }
  return ids;
}

}  // namespace lithium
