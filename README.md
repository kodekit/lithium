# Lithium

A small Chromium browser with containers, workspaces and a compact, boxed
layout. Everything else is Chromium.

| Feature | State | Plan and details |
| --- | --- | --- |
| Containers: separate cookies and sign-ins per tab | done | [docs/containers.md](docs/containers.md) |
| Compact tabs and address bar | done | [docs/compact-ui.md](docs/compact-ui.md) |
| Workspaces: named sets of tabs | done | [docs/workspaces.md](docs/workspaces.md) |
| Tab stacking | planned for version 2 | [docs/tab-stacking.md](docs/tab-stacking.md) |

The Chromium version is in [CHROMIUM_VERSION](CHROMIUM_VERSION).

## How this repository is organised

It holds only what differs from Chromium, so that a new Chromium version can be
picked up by changing one line.

| Path | Contents |
| --- | --- |
| `src/` | New files, copied into the Chromium source tree |
| `patches/` | Changes to Chromium's own files, in the order of `patches/series` |
| `args/` | Build settings |
| `tools/` | Scripts to download, patch, build and package |
| `branding/` | Script that draws the icons |

Rules that keep updates easy:

- Code goes into new files under `src/lithium`. A patch only connects it to
  Chromium, in as few lines as possible.
- Each patch is about one thing.
- `src/brave` holds the container engine of the Brave browser, with the same
  paths as there, so that it can be compared and updated.

See [docs/building.md](docs/building.md) to build it and
[docs/updating.md](docs/updating.md) to move to a newer Chromium.

## Licences

Lithium's own code is under the BSD licence that Chromium uses. The files in
`src/brave` are from the [Brave browser](https://github.com/brave/brave-core)
and under the [Mozilla Public License 2.0](src/brave/LICENSE). That licence
asks you to tell people you give the app to where its source is: this
repository. Vivaldi served as an example for the
design; none of its code is included.

The four `patches/containers/brave-*.patch` files and some small edits in
`src/brave` were taken from the Helium browser's version of Brave's containers,
under the same Mozilla licence. They are to be replaced.
