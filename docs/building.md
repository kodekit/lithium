# Building

## With GitHub Actions

The workflow [Build macOS](../.github/workflows/build-mac.yml) makes the disk
image for Intel Macs. Start it from the Actions tab, by pushing a tag such as
`v1.0`, or by changing `.github/build-request` on a branch.

1. Five machines each compile a fifth of the files and save the results.
2. One machine puts them together, links the app and makes the disk image. It
   is the artifact `Lithium-macos-x64` of the run.
3. An Intel Mac opens the app from the disk image and loads a page. The log and
   screenshots are in the artifact `launch-test`.

The first build takes many hours. Later ones reuse everything that did not
change. If a compile job runs out of time or finds no machine, run the failed
jobs again: they continue where they stopped.

The compile machines have Apple chips, because GitHub has more of them, and
compile for Intel.

## On a Mac

You need Xcode, Python 3.11 or newer, about 100 GB of free disk space, and
`brew install ccache` to make later builds faster.

    tools/fetch.py build/src --target-cpu x64
    tools/apply.py build/src
    tools/build.py build/src --args mac-x64
    tools/package_dmg.sh build/src Lithium-macos-x64.dmg

Use `arm64` and `mac-arm64` for Macs with an Apple chip.

## On Linux

You need Python 3.11 or newer and about 60 GB of free disk space. This makes a
package for Debian 13, Ubuntu 22.04 and newer:

    tools/fetch.py build/src
    tools/apply.py build/src
    tools/build.py build/src --args linux-x64
    tools/package_deb.sh build/src lithium_amd64.deb

The workflow [Build Linux](../.github/workflows/build-linux.yml) does the same
on GitHub, spread over five machines, and then installs and starts the package
on Debian 13. Start it from the Actions tab or by changing
`.github/build-request-linux` on a branch.

For development, a build with internal checks that links quickly:

    tools/build.py build/src --args linux-dev --out out/Dev

## Signing

Without an Apple Developer ID the app is signed "ad hoc". It runs, but macOS
blocks it the first time it is opened. Allow it in System Settings, Privacy &
Security, "Open Anyway", or with

    xattr -dr com.apple.quarantine /Applications/Lithium.app

After each update macOS may also ask once whether Lithium may use its keychain
entry, "Lithium Safe Storage", which protects saved cookies and passwords.

To sign with a certificate, set `LITHIUM_SIGNING_IDENTITY` to its name before
running `tools/package_dmg.sh`. For an app that opens without a question, it
also has to be notarised by Apple, which the script does not do.

## Status

As of 30 December 2026 there is a tested release for Linux (`.deb`, Debian 13)
and one for macOS on Intel (`.dmg`, tested on macOS 26.7.3).
The workspace bar and `docs/defaults.md` came after that and are tested on Linux
only. The 28 pixel address bar of macOS has not been built yet.

For the next macOS build, remove the line `parts: [5]` from
`.github/build-request`, which asks for a single part only. To pack an existing
build again, change `.github/repackage-request`.

`tools/launch_test.sh` tests the disk image on an Intel Mac at GitHub: pages
open, Lithium quits, and `containers.py` below. The icon service of macOS does
not answer on those machines, and Chromium's Share menu waits for it without a
limit, so the test runs without the sharing services when macOS hangs on them
without any browser, too.

`tools/tests/` drives a Linux build in a virtual display. Give it the build with
`LITHIUM_OUT=<source>/out/L`.

| Test | Checks |
| --- | --- |
| `containers.py` | containers keep their data apart, also after a restart |
| `container_groups.py` | tab groups and windows without an opener stay in their container |
| `container_delete.py` | deleting a container erases its data at the next start, once no tab uses it |
| `workspace_groups.py` | deleting a workspace that holds a tab group does not close the browser |

Not tried: workspaces together with split view. On macOS also not workspaces,
tab groups, full screen, the Share menu and a graphics card.
