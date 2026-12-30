#!/bin/bash
# Signs the built app for local use and packs it into a disk image.
#
# Usage: tools/package_dmg.sh <source directory> <output.dmg> [out directory]
#        tools/package_dmg.sh <Lithium.app> <output.dmg>
#
# The signature is "ad hoc": it has no Apple Developer ID behind it, so macOS
# asks for confirmation the first time the app is opened. docs/building.md
# explains how to sign with a real certificate.
set -euo pipefail

source_dir="$1"
dmg="$2"
out="${3:-out/Lithium}"
app="$source_dir/$out/Lithium.app"
case "$source_dir" in *.app) app="$source_dir" ;; esac

# Work on a copy, so that signing does not disturb incremental builds.
staging="$(mktemp -d)"
trap 'rm -rf "$staging"' EXIT
mkdir "$staging/image" "$staging/check"
signed="$staging/image/Lithium.app"
ditto "$app" "$signed"
xattr -cr "$signed"

codesign --force --deep --sign "${LITHIUM_SIGNING_IDENTITY:--}" "$signed"
codesign --verify --deep --strict --verbose=1 "$signed"

# Not Chromium's pkg-dmg: its images give the files Finder information, which
# breaks the strict check of the signature.
ln -s /Applications "$staging/image/Applications"
rm -f "$dmg"
for attempt in 1 2 3; do
  # "Resource busy" happens now and then and goes away by itself.
  hdiutil create -srcfolder "$staging/image" -volname Lithium -fs HFS+ \
    -format ULMO -ov "$dmg" && break
  [ "$attempt" -lt 3 ] || exit 1
  sleep 10
done

# The app has to be intact as it comes out of the image, too.
hdiutil attach "$dmg" -nobrowse -readonly -mountpoint "$staging/check"
result=0
codesign --verify --deep --strict --verbose=1 "$staging/check/Lithium.app" ||
  result=1
hdiutil detach "$staging/check" || hdiutil detach -force "$staging/check"
[ "$result" = 0 ] || exit 1
ls -lh "$dmg"
shasum -a 256 "$dmg"
