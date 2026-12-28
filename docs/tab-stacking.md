# Tab stacking (version 2)

Not implemented yet. This is the plan.

Vivaldi puts tabs on top of each other in a "stack", in one of three styles:
compact (small marks above one tab), accordion (the stack opens in place) and
two-level (a second row shows the tabs of the stack).

Chromium's tab groups already are most of a stack: a named, coloured set of
adjacent tabs that can be collapsed, saved, dragged and restored. So a stack
will be a tab group that is drawn differently. That way it needs no storage of
its own and works with extensions, workspaces and session restore at once.

1. **Accordion.** A group whose header looks like a tab, with the icon and title
   of the last used tab and the number of tabs. It opens when it is clicked and
   closes when another tab is chosen. This changes `TabGroupHeader` and when
   groups collapse.
2. **Creating stacks by dragging** one tab onto the middle of another. This
   needs a third result, next to "before" and "after", where the drag code
   chooses the position.
3. **Two-level.** A second strip below the first shows the tabs of the active
   stack. The tab strip can already leave out tabs, which workspaces use; the
   second strip is a tab strip that leaves out everything but the stack. This is
   the largest step.
4. **Compact**, as a variant of the accordion that never opens but shows a mark
   for each tab.
5. A setting to choose the style, with accordion as the default.

Step 1 and 2 are useful on their own and would be released first.
