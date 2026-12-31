# Compact tabs and address bar

## Plan

Vivaldi draws tabs, buttons and the address bar as flat boxes with
small corners and little space around them. Chromium keeps nearly all of these
sizes in a few places, so Lithium changes the numbers there instead of drawing
its own window.

| What | Chromium | Lithium |
| --- | --- | --- |
| Height of a tab | 34 | 28 |
| Address bar | 34 | 30, on macOS 28 |
| Toolbar buttons and tab strip buttons | 34 and 28 | 30 (macOS 28) and 26 |
| Corners of tabs | 10, with curved feet | 6, straight sides |
| Corners of buttons, fields and the address bar | round ends | at most 6 |

Sizes are in `patches/ui/compact-layout.patch`:

- `layout_constants.cc`: heights and spacing
- `layout_provider.cc`: corners of all standard controls and dialogs
- `tab_style.cc` and `horizontal_tab_style_views.cc`: shape of the tabs
- the `.mm` files: position of the three window buttons on macOS

`patches/ui/one-surface.patch` gives the tab strip and the toolbar one colour,
with the active tab and the address bar as soft fields on it. The colours are
worked out from the theme in `src/lithium/browser/ui/color`, so they also follow
light and dark mode and the system theme.

`patches/ui/defaults.patch` turns Memory Saver on, and leaves the buttons for
AI Mode, Google Lens and tab search out of the way. All can be changed back in
the settings.

The address bar begins where the tabs begin; back, forward and reload stay at
the start of the toolbar. `AlignAddressBarWithTabs` in
`src/lithium/browser/ui/views/workspaces/workspace_bar.cc` does this, and gives
the space back in narrow windows. With vertical tabs there is nothing to align.

The toolbar has no media button, and the address bar no icon to install a
website (`patches/defaults/fixed-settings.patch`).

The larger sizes for touch screens are unchanged.

Chromium's own vertical tabs (right-click the tab strip) use the same sizes.

## Checks after an update

Look at the window with one tab, many tabs, pinned tabs, a tab group and split
view; in light and dark mode; with vertical tabs; and in full screen on macOS.
The window buttons must be centred in the tab strip.
