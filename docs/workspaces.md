# Workspaces

A workspace is a named set of tabs. A window shows one workspace at a time, and
switching replaces the tabs in the tab strip, as in Vivaldi.

## Plan

Two ways were considered:

- A tab strip model for each workspace. Much of Chromium assumes that a window
  has exactly one, so this would mean changes in many places.
- One model for all tabs of the window, in which each tab knows its workspace
  and the tab strip leaves out the others. Lithium does this. Pages stay loaded
  when switching, and extensions, tab search and session restore keep working,
  because for them nothing has changed.

Rules:

- The shown workspace is always the one of the active tab. Whatever activates a
  tab, such as tab search or a notification, also switches to its workspace.
- Every window has a main workspace, shown as "Workspaces". A named workspace is open in at most one
  window; choosing it elsewhere brings that window to the front.
- The tabs of named workspaces are also saved to disk. After their window was
  closed, choosing the workspace opens them again.
- Tab groups and split views are always entirely in one workspace.

| Part | Where |
| --- | --- |
| List of workspaces, saved tabs | `workspace_service`, `workspace_snapshot` in `src/lithium/browser/ui/workspaces` |
| What a window shows, switching, moving tabs | `workspace_controller` |
| Menu, button, dialogs | `workspace_menu` and `src/lithium/browser/ui/views/workspaces` |
| Tab order, closing, selecting, session restore | `patches/workspaces/tab-model.patch` |
| Leaving tabs out of the tab strip | `horizontal-tab-strip.patch`, `vertical-tab-strip.patch` |
| Button next to the tabs, tab context menu | `workspace-button.patch`, `tab-menu.patch` |

The list is in the preference `lithium.workspaces.list`, the width of the button
in `lithium.workspaces.button_width`, the tabs are in
`Lithium Workspaces` in the profile folder.

## Use

- The button to the left of the tabs lists the workspaces, and creates, renames
  and deletes them.
- Right-click a tab, "Move to workspace", to move the selected tabs.

- Drag the line between the button and the tabs to change the width of the
  button (100 to 320, normally 140). It is the same in all windows and does not
  depend on the name of the workspace. A double click on the line resets it.

## Limits

- Dragging the only visible tab out of a window that has more workspaces opens
  it in a new window, as with several tabs.
- When a workspace is opened again from disk, a split view comes back as
  separate tabs.
- The "Tab" menu of macOS lists the tabs of all workspaces of the window.
- There are no keyboard shortcuts yet.
- Workspaces are not available in Incognito windows and are not synced.

## Checks after an update

1. Create a workspace, open tabs, switch back and forth with pinned tabs, a tab
   group and a split view on both sides.
2. Close all tabs of the shown workspace: the window stays open and shows
   another one.
3. Close other tabs, close tabs to the right, select all: only visible tabs.
4. Drag tabs past the ends of the tab strip and into a group.
5. Quit and start again with "Continue where you left off": same workspaces.
6. Close the window, open a new one and choose the workspace: its tabs are back.
7. The same with vertical tabs.
