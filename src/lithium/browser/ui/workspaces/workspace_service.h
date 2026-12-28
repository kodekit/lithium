// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SERVICE_H_
#define LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SERVICE_H_

#include <optional>
#include <string>
#include <vector>

#include "base/containers/flat_set.h"
#include "base/files/file_path.h"
#include "base/functional/callback_forward.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/observer_list.h"
#include "base/observer_list_types.h"
#include "components/keyed_service/core/keyed_service.h"

class PrefRegistrySimple;
class PrefService;

namespace base {
class SequencedTaskRunner;
}  // namespace base

namespace lithium {

class WorkspaceController;
struct WorkspaceSnapshot;

struct Workspace {
  std::string id;
  std::u16string name;
};

// Keeps the list of workspaces of a profile and, on disk, the tabs of each of
// them. The main workspace, which has an empty id, is not part of it: every
// window has its own.
class WorkspaceService : public KeyedService {
 public:
  class Observer : public base::CheckedObserver {
   public:
    // A workspace was added, renamed or deleted.
    virtual void OnWorkspacesChanged() = 0;
  };

  WorkspaceService(PrefService* prefs, const base::FilePath& profile_path);
  WorkspaceService(const WorkspaceService&) = delete;
  WorkspaceService& operator=(const WorkspaceService&) = delete;
  ~WorkspaceService() override;

  static void RegisterProfilePrefs(PrefRegistrySimple* registry);

  std::vector<Workspace> GetWorkspaces() const;
  std::optional<Workspace> GetWorkspace(const std::string& id) const;

  // Returns the id of the new workspace.
  std::string Create(const std::u16string& name);
  void Rename(const std::string& id, const std::u16string& name);
  void Delete(const std::string& id);

  // The tabs a workspace had the last time they were saved.
  int GetSavedTabCount(const std::string& id) const;
  void SaveTabs(const std::string& id, const WorkspaceSnapshot& snapshot);
  using LoadCallback =
      base::OnceCallback<void(std::optional<WorkspaceSnapshot>)>;
  void LoadTabs(const std::string& id, LoadCallback callback);

  // Every window that supports workspaces registers its controller.
  void AddController(WorkspaceController* controller);
  void RemoveController(WorkspaceController* controller);

  // Returns the window `id` is open in, if any. A workspace is never open in
  // two windows at once.
  WorkspaceController* FindController(const std::string& id) const;

  void AddObserver(Observer* observer);
  void RemoveObserver(Observer* observer);

 private:
  base::FilePath GetPath(const std::string& id) const;
  void NotifyChanged();

  const raw_ptr<PrefService> prefs_;
  const base::FilePath directory_;
  const scoped_refptr<base::SequencedTaskRunner> file_task_runner_;
  std::vector<raw_ptr<WorkspaceController>> controllers_;
  base::ObserverList<Observer> observers_;
};

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_WORKSPACES_WORKSPACE_SERVICE_H_
