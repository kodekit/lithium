#!/bin/bash
# Signs the built app for local use and packs it into a disk image.
#
# Usage: tools/package_dmg.sh <source directory> <output.dmg> [out directory]
#
# The signature is "ad hoc": it has no Apple Developer ID behind it, so macOS
# asks for confirmation the first time the app is opened. docs/building.md
# explains how to sign with a real certificate.
set -euo pipefail

source_dir="$1"
dmg="$2"
out="${3:-out/Lithium}"
app="$source_dir/$out/Lithium.app"

# Work on a copy, so that signing does not disturb incremental builds.
staging="$(mktemp -d)"
trap 'rm -rf "$staging"' EXIT
ditto "$app" "$staging/Lithium.app"
xattr -cr "$staging/Lithium.app"

codesign --force --deep --sign "${LITHIUM_SIGNING_IDENTITY:--}" \
  "$staging/Lithium.app"
codesign --verify --deep --strict --verbose=1 "$staging/Lithium.app"

rm -f "$dmg"
"$source_dir/chrome/installer/mac/pkg-dmg" \
  --sourcefile \
  --source "$staging/Lithium.app" \
  --target "$dmg" \
  --volname Lithium \
  --format ULMO \
  --icon "$staging/Lithium.app/Contents/Resources/app.icns" \
  --symlink /Applications:/Applications
ls -lh "$dmg"
shasum -a 256 "$dmg"
