// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_service.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "base/check.h"
#include "base/containers/span.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/files/important_file_writer.h"
#include "base/functional/bind.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/uuid.h"
#include "base/values.h"
#include "brave/components/containers/content/browser/storage_partition_utils.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "lithium/browser/ui/workspaces/workspace_controller.h"
#include "lithium/browser/ui/workspaces/workspace_prefs.h"
#include "lithium/browser/ui/workspaces/workspace_snapshot.h"

namespace lithium {

namespace {

constexpr base::FilePath::CharType kDirectory[] =
    FILE_PATH_LITERAL("Lithium Workspaces");
constexpr base::FilePath::CharType kExtension[] = FILE_PATH_LITERAL(".tabs");

const base::DictValue* FindEntry(const base::ListValue& list,
                                 const std::string& id) {
  for (const base::Value& value : list) {
    const base::DictValue* const entry = value.GetIfDict();
    const std::string* const entry_id =
        entry ? entry->FindString(kWorkspaceIdKey) : nullptr;
    if (entry_id && *entry_id == id) {
      return entry;
    }
  }
  return nullptr;
}

base::DictValue* FindEntry(base::ListValue& list, const std::string& id) {
  return const_cast<base::DictValue*>(FindEntry(std::as_const(list), id));
}

std::optional<Workspace> ReadWorkspace(const base::DictValue* entry) {
  if (!entry) {
    return std::nullopt;
  }
  const std::string* const id = entry->FindString(kWorkspaceIdKey);
  const std::string* const name = entry->FindString(kWorkspaceNameKey);
  // The id is also a file name, so nothing but a UUID will do.
  if (!id || !name || !base::Uuid::ParseLowercase(*id).is_valid()) {
    return std::nullopt;
  }
  return Workspace{.id = *id, .name = base::UTF8ToUTF16(*name)};
}

base::ListValue GetContainerIds(const WorkspaceSnapshot& snapshot) {
  base::flat_set<std::string> ids;
  for (const WorkspaceSnapshot::Tab& tab : snapshot.tabs) {
    for (const sessions::SerializedNavigationEntry& entry : tab.navigations) {
      const auto& key = entry.storage_partition_key();
      if (key && containers::IsContainersStoragePartitionKey(key->first,
                                                             key->second)) {
        ids.insert(key->second);
      }
    }
  }
  base::ListValue list;
  for (const std::string& id : ids) {
    list.Append(id);
  }
  return list;
}

void WriteFile(const base::FilePath& path, const std::string& data) {
  if (base::CreateDirectory(path.DirName())) {
    base::ImportantFileWriter::WriteFileAtomically(path, data);
  }
}

// Deletes the files of workspaces that no longer exist.
void DeleteOtherFiles(const base::FilePath& directory,
                      const base::flat_set<base::FilePath>& known_files) {
  base::FileEnumerator files(directory, /*recursive=*/false,
                             base::FileEnumerator::FILES);
  for (base::FilePath path = files.Next(); !path.empty(); path = files.Next()) {
    if (path.MatchesExtension(kExtension) && !known_files.contains(path)) {
      base::DeleteFile(path);
    }
  }
}

}  // namespace

WorkspaceService::WorkspaceService(PrefService* prefs,
                                   const base::FilePath& profile_path)
    : prefs_(prefs),
      directory_(profile_path.Append(kDirectory)),
      file_task_runner_(base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::BLOCK_SHUTDOWN})) {
  std::vector<base::FilePath> known_files;
  for (const Workspace& workspace : GetWorkspaces()) {
    known_files.push_back(GetPath(workspace.id));
  }
  file_task_runner_->PostTask(
      FROM_HERE,
      base::BindOnce(&DeleteOtherFiles, directory_,
                     base::flat_set<base::FilePath>(std::move(known_files))));
}

WorkspaceService::~WorkspaceService() {
  CHECK(controllers_.empty());
}

// static
void WorkspaceService::RegisterProfilePrefs(PrefRegistrySimple* registry) {
  registry->RegisterListPref(kWorkspacesPref);
  registry->RegisterIntegerPref(kWorkspacesButtonWidthPref,
                                kDefaultWorkspacesButtonWidth);
}

std::vector<Workspace> WorkspaceService::GetWorkspaces() const {
  std::vector<Workspace> workspaces;
  for (const base::Value& value : prefs_->GetList(kWorkspacesPref)) {
    if (std::optional<Workspace> workspace = ReadWorkspace(value.GetIfDict())) {
      workspaces.push_back(*std::move(workspace));
    }
  }
  return workspaces;
}

std::optional<Workspace> WorkspaceService::GetWorkspace(
    const std::string& id) const {
  return ReadWorkspace(FindEntry(prefs_->GetList(kWorkspacesPref), id));
}

std::string WorkspaceService::Create(const std::u16string& name) {
  const std::string id = base::Uuid::GenerateRandomV4().AsLowercaseString();
  {
    ScopedListPrefUpdate update(prefs_, kWorkspacesPref);
    update->Append(base::DictValue()
                       .Set(kWorkspaceIdKey, id)
                       .Set(kWorkspaceNameKey, base::UTF16ToUTF8(name)));
  }
  NotifyChanged();
  return id;
}

void WorkspaceService::Rename(const std::string& id,
                              const std::u16string& name) {
  {
    ScopedListPrefUpdate update(prefs_, kWorkspacesPref);
    if (base::DictValue* const entry = FindEntry(*update, id)) {
      entry->Set(kWorkspaceNameKey, base::UTF16ToUTF8(name));
    }
  }
  NotifyChanged();
}

void WorkspaceService::Delete(const std::string& id) {
  if (!GetWorkspace(id)) {
    return;
  }
  file_task_runner_->PostTask(
      FROM_HERE,
      base::BindOnce(base::IgnoreResult(&base::DeleteFile), GetPath(id)));
  {
    ScopedListPrefUpdate update(prefs_, kWorkspacesPref);
    update->EraseIf([&id](const base::Value& value) {
      const base::DictValue* const entry = value.GetIfDict();
      const std::string* const entry_id =
          entry ? entry->FindString(kWorkspaceIdKey) : nullptr;
      return entry_id && *entry_id == id;
    });
  }
  NotifyChanged();
}

int WorkspaceService::GetSavedTabCount(const std::string& id) const {
  const base::DictValue* const entry =
      FindEntry(prefs_->GetList(kWorkspacesPref), id);
  return entry ? entry->FindInt(kWorkspaceTabCountKey).value_or(0) : 0;
}

void WorkspaceService::SaveTabs(const std::string& id,
                                const WorkspaceSnapshot& snapshot) {
  if (!GetWorkspace(id)) {
    return;
  }
  {
    ScopedListPrefUpdate update(prefs_, kWorkspacesPref);
    base::DictValue* const entry = FindEntry(*update, id);
    entry->Set(kWorkspaceTabCountKey, static_cast<int>(snapshot.tabs.size()));
    entry->Set(kWorkspaceContainersKey, GetContainerIds(snapshot));
  }
  file_task_runner_->PostTask(
      FROM_HERE, base::BindOnce(&WriteFile, GetPath(id), snapshot.Serialize()));
}

void WorkspaceService::LoadTabs(const std::string& id, LoadCallback callback) {
  if (!GetWorkspace(id)) {
    std::move(callback).Run(std::nullopt);
    return;
  }
  file_task_runner_->PostTaskAndReplyWithResult(
      FROM_HERE, base::BindOnce(&base::ReadFileToBytes, GetPath(id)),
      base::BindOnce(
          [](LoadCallback callback, std::optional<std::vector<uint8_t>> data) {
            std::move(callback).Run(data ? WorkspaceSnapshot::Parse(*data)
                                         : std::nullopt);
          },
          std::move(callback)));
}

void WorkspaceService::AddController(WorkspaceController* controller) {
  controllers_.push_back(controller);
}

void WorkspaceService::RemoveController(WorkspaceController* controller) {
  std::erase(controllers_, controller);
}

WorkspaceController* WorkspaceService::FindController(
    const std::string& id) const {
  const auto it = std::ranges::find_if(
      controllers_,
      [&id](WorkspaceController* it) { return it->HasWorkspace(id); });
  return it == controllers_.end() ? nullptr : it->get();
}

void WorkspaceService::AddObserver(Observer* observer) {
  observers_.AddObserver(observer);
}

void WorkspaceService::RemoveObserver(Observer* observer) {
  observers_.RemoveObserver(observer);
}

base::FilePath WorkspaceService::GetPath(const std::string& id) const {
  return directory_.AppendASCII(id).AddExtension(kExtension);
}

void WorkspaceService::NotifyChanged() {
  observers_.Notify(&Observer::OnWorkspacesChanged);
}

}  // namespace lithium
