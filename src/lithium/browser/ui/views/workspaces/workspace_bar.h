// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_UI_VIEWS_WORKSPACES_WORKSPACE_BAR_H_
#define LITHIUM_BROWSER_UI_VIEWS_WORKSPACES_WORKSPACE_BAR_H_

#include <memory>
#include <optional>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "components/prefs/pref_change_registrar.h"
#include "ui/base/interaction/element_identifier.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/resize_area_delegate.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"

class BrowserWindowInterface;

namespace gfx {
class Insets;
}  // namespace gfx

namespace lithium {

class WorkspaceButton;

// The start of a horizontal tab strip: the workspaces button, and a line that
// separates it from the tabs. Its width does not depend on the name of the
// workspace, so the tabs stay where they are. Dragging the line changes the
// width in all windows, a double click resets it.
class WorkspaceBar : public views::View,
                     public views::ViewObserver,
                     public views::ResizeAreaDelegate {
  METADATA_HEADER(WorkspaceBar, views::View)

 public:
  DECLARE_CLASS_ELEMENT_IDENTIFIER_VALUE(kElementId);

  // Returns null if windows like `browser` have no workspaces.
  static std::unique_ptr<WorkspaceBar> MaybeCreate(
      BrowserWindowInterface* browser);

  WorkspaceBar(BrowserWindowInterface* browser,
               std::unique_ptr<WorkspaceButton> button);
  WorkspaceBar(const WorkspaceBar&) = delete;
  WorkspaceBar& operator=(const WorkspaceBar&) = delete;
  ~WorkspaceBar() override;

  // Space around the button that belongs to it for clicks.
  void SetButtonInsets(const gfx::Insets& insets);

  // Where the first tab begins, from the start of the window.
  int GetTabsStart() const;

  void ResetWidth();

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void Layout(PassKey) override;
  void AddedToWidget() override;
  void OnBoundsChanged(const gfx::Rect& previous_bounds) override;

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* observed_view) override;
  void OnViewIsDeleting(views::View* observed_view) override;

  // views::ResizeAreaDelegate:
  void OnResize(int resize_amount, bool done_resizing) override;

 private:
  void SetWidth(int width);
  void OnWidthPrefChanged();

  // The address bar begins where the tabs do, so it follows them.
  void UpdateToolbar();
  void UpdateToolbarSoon();

  const raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<WorkspaceButton> button_;
  raw_ptr<views::View> divider_;
  int width_;
  // The width when the drag of the divider began.
  std::optional<int> initial_width_;
  // What the toolbar was last told.
  std::optional<int> tabs_start_;
  PrefChangeRegistrar pref_change_registrar_;
  base::ScopedObservation<views::View, views::ViewObserver> parent_observation_{
      this};
  base::WeakPtrFactory<WorkspaceBar> weak_ptr_factory_{this};
};

// Lets `address_bar` begin where the tabs do, if they are in a horizontal strip
// with a WorkspaceBar. In narrow windows it keeps some of the space before it.
// Call this at the end of each layout of the toolbar.
void AlignAddressBarWithTabs(views::View* address_bar);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_UI_VIEWS_WORKSPACES_WORKSPACE_BAR_H_
