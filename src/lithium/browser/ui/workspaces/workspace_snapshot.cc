// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_snapshot.h"

#include <utility>

#include "base/containers/span.h"
#include "base/pickle.h"
#include "base/strings/string_view_util.h"

namespace lithium {

namespace {

constexpr int kVersion = 1;

// Pages with a larger saved state, such as long filled-in forms, are kept
// without the parts that do not fit. This is the limit of session restore.
constexpr int kMaxNavigationSize = 64 * 1024 - 1024;

// No sane snapshot has more entries. Protects against a broken file.
constexpr int kMaxCount = 100'000;

bool ReadCount(base::PickleIterator& iterator, int& count) {
  return iterator.ReadInt(&count) && count >= 0 && count <= kMaxCount;
}

bool ReadGroup(base::PickleIterator& iterator,
               WorkspaceSnapshot::Group& group) {
  std::u16string title;
  int color;
  bool collapsed;
  if (!iterator.ReadString16(&title) || !iterator.ReadInt(&color) ||
      !iterator.ReadBool(&collapsed) || !iterator.ReadString(&group.saved_id)) {
    return false;
  }
  if (color < 0 ||
      color >= static_cast<int>(tab_groups::TabGroupColorId::kNumEntries)) {
    return false;
  }
  group.visual_data = tab_groups::TabGroupVisualData(
      std::move(title), static_cast<tab_groups::TabGroupColorId>(color),
      collapsed);
  return true;
}

bool ReadTab(base::PickleIterator& iterator,
             int group_count,
             WorkspaceSnapshot::Tab& tab) {
  int64_t last_active;
  int group;
  int navigation_count;
  if (!iterator.ReadBool(&tab.pinned) || !iterator.ReadBool(&tab.active) ||
      !iterator.ReadInt64(&last_active) || !iterator.ReadInt(&group) ||
      !iterator.ReadInt(&tab.selected_navigation) ||
      !ReadCount(iterator, navigation_count)) {
    return false;
  }
  tab.last_active =
      base::Time::FromDeltaSinceWindowsEpoch(base::Microseconds(last_active));
  if (group >= group_count) {
    return false;
  }
  if (group >= 0) {
    tab.group = group;
  }
  if (tab.selected_navigation < 0 ||
      tab.selected_navigation >= navigation_count) {
    return false;
  }
  for (int i = 0; i < navigation_count; ++i) {
    if (!tab.navigations.emplace_back().ReadFromPickle(&iterator)) {
      return false;
    }
  }
  return true;
}

}  // namespace

WorkspaceSnapshot::Tab::Tab() = default;
WorkspaceSnapshot::Tab::Tab(const Tab&) = default;
WorkspaceSnapshot::Tab::Tab(Tab&&) = default;
WorkspaceSnapshot::Tab& WorkspaceSnapshot::Tab::operator=(const Tab&) = default;
WorkspaceSnapshot::Tab& WorkspaceSnapshot::Tab::operator=(Tab&&) = default;
WorkspaceSnapshot::Tab::~Tab() = default;

WorkspaceSnapshot::WorkspaceSnapshot() = default;
WorkspaceSnapshot::WorkspaceSnapshot(const WorkspaceSnapshot&) = default;
WorkspaceSnapshot::WorkspaceSnapshot(WorkspaceSnapshot&&) = default;
WorkspaceSnapshot& WorkspaceSnapshot::operator=(const WorkspaceSnapshot&) =
    default;
WorkspaceSnapshot& WorkspaceSnapshot::operator=(WorkspaceSnapshot&&) = default;
WorkspaceSnapshot::~WorkspaceSnapshot() = default;

std::string WorkspaceSnapshot::Serialize() const {
  base::Pickle pickle;
  pickle.WriteInt(kVersion);
  pickle.WriteInt(static_cast<int>(groups.size()));
  for (const Group& group : groups) {
    pickle.WriteString16(group.visual_data.title());
    pickle.WriteInt(static_cast<int>(group.visual_data.color()));
    pickle.WriteBool(group.visual_data.is_collapsed());
    pickle.WriteString(group.saved_id);
  }
  pickle.WriteInt(static_cast<int>(tabs.size()));
  for (const Tab& tab : tabs) {
    pickle.WriteBool(tab.pinned);
    pickle.WriteBool(tab.active);
    pickle.WriteInt64(
        tab.last_active.ToDeltaSinceWindowsEpoch().InMicroseconds());
    pickle.WriteInt(tab.group.value_or(-1));
    pickle.WriteInt(tab.selected_navigation);
    pickle.WriteInt(static_cast<int>(tab.navigations.size()));
    for (const sessions::SerializedNavigationEntry& entry : tab.navigations) {
      entry.WriteToPickle(kMaxNavigationSize, &pickle);
    }
  }
  return std::string(base::as_string_view(pickle.AsBytes()));
}

// static
std::optional<WorkspaceSnapshot> WorkspaceSnapshot::Parse(
    base::span<const uint8_t> data) {
  base::PickleIterator iterator = base::PickleIterator::WithData(data);
  int version;
  if (!iterator.ReadInt(&version) || version != kVersion) {
    return std::nullopt;
  }

  WorkspaceSnapshot snapshot;
  int group_count;
  if (!ReadCount(iterator, group_count)) {
    return std::nullopt;
  }
  for (int i = 0; i < group_count; ++i) {
    if (!ReadGroup(iterator, snapshot.groups.emplace_back())) {
      return std::nullopt;
    }
  }
  int tab_count;
  if (!ReadCount(iterator, tab_count)) {
    return std::nullopt;
  }
  for (int i = 0; i < tab_count; ++i) {
    if (!ReadTab(iterator, group_count, snapshot.tabs.emplace_back())) {
      return std::nullopt;
    }
  }
  return snapshot;
}

}  // namespace lithium
