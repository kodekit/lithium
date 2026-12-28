# Building

## With GitHub Actions

The workflow [Build macOS](../.github/workflows/build-mac.yml) makes the disk
image for Intel Macs. Start it from the Actions tab, by pushing a tag such as
`v1.0`, or by changing `.github/build-request` on a branch.

1. Five machines each compile a fifth of the files and save the results.
2. One machine puts them together, links the app and makes the disk image. It
   is the artifact `Lithium-macos-x64` of the run.
3. An Intel Mac opens the app from the disk image and loads a page. The log and
   a screenshot are in the artifact `launch-test`.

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

## On Linux, for development

    tools/fetch.py build/src
    tools/apply.py build/src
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
