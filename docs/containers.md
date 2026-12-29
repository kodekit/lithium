# Containers

A container is a separate set of cookies, sign-ins and site data inside the
same profile. A tab is either in one container or in none.

## Plan

Browsers do this in two ways:

- Firefox adds the container to the key under which every kind of data is
  stored. Chromium has no such key, so this would mean changes all over it.
- Brave gives each container a `StoragePartition` of its own, which is
  Chromium's existing way to keep data apart (it was made for apps).

Lithium uses Brave's engine, because it is in use, builds on what Chromium
already offers, and is kept up to date by Brave. Only Brave's engine is
included, without the rest of Brave. The user interface is new.

| Part | Where |
| --- | --- |
| Engine, from brave-core (last compared with commit `ae3cd857c1`) | `src/brave` |
| Its hooks into Chromium: navigation, new windows, zoom | `patches/containers/brave-tabs.patch` |
| Session restore and recently closed tabs | `patches/containers/brave-sessions.patch` |
| Pinned tabs and the command line | `patches/containers/brave-startup.patch` |
| Saved tab groups | `patches/containers/saved-tabs.patch` |
| Clearing browsing data, push messages | `patches/containers/profile-services.patch` |
| Menus and tab marks | `patches/containers/lithium-ui.patch`, `src/lithium/browser/ui/containers`, `src/lithium/browser/ui/views/containers` |

Differences from Brave's engine: it does not need Brave's colours, icons,
settings page or word list; containers are on by default and not synced; a
container that was deleted can no longer be chosen for new tabs.

## Use

- New tab: right-click the New Tab button, or the Lithium menu.
- Link: right-click it, "Open link in container".
- Open tab: right-click it to open a copy in another container.
- "Manage containers" in those menus adds, edits and deletes containers.

Tabs in a container have a line in its colour, and its icon is in the address
bar; point at it to see the name. Links and new windows stay in the container of their page.

## Limits

- Passwords, history, bookmarks, extensions and site permissions are shared by
  all containers of a profile, as in Firefox and Brave.
- Push messages do not work in containers. Chromium delivers them to the normal
  storage only.
- Settings, "Third-party cookies", "See all site data" shows only data outside
  containers. "Clear browsing data" covers containers as well.
- The data of a deleted container is erased at the next start, once no open or
  recently closed tab uses it.
- Saved tab groups remember the containers of their tabs on this device only.
- There are no rules yet that always open a site in a certain container.

## Checks after an update

1. Sign in to a site in one container. A normal tab and another container must
   not be signed in.
2. Open a link in a new tab and a pop-up window from there: same container.
3. Quit with container tabs open, one of them pinned, and start again.
4. Close a container tab and reopen it. Do the same with a tab group.
5. "Clear browsing data", then reload the site in the container: signed out.
6. Delete a container, close its tabs, delete the browsing data and start again:
   its folder under `Storage/ext/containers` in the profile is gone.
