#!/bin/bash
# Packs a finished Linux build as a Debian package.
# Usage: tools/package_deb.sh <source directory> <output.deb> [build directory]
set -euo pipefail

source=$1
output=$2
build=$source/${3:-out/Lithium}
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# shellcheck disable=SC1091
. "$source/chrome/VERSION"
version=$MAJOR.$MINOR.$BUILD.$PATCH-${LITHIUM_REVISION:-1}

package=$work/lithium
app=$package/usr/lib/lithium
mkdir -p "$app/locales" "$package/DEBIAN" "$package/usr/bin" \
  "$package/usr/share/applications" "$package/usr/share/doc/lithium"

# The program and what it loads while it runs.
files=(chrome chrome_crashpad_handler icudtl.dat resources.pak
  chrome_100_percent.pak chrome_200_percent.pak v8_context_snapshot.bin
  libEGL.so libGLESv2.so libvulkan.so.1 libvk_swiftshader.so
  vk_swiftshader_icd.json libqt5_shim.so libqt6_shim.so)
for file in "${files[@]}"; do
  cp "$build/$file" "$app/"
done
cp "$build"/locales/*.pak "$app/locales/"
for directory in MEIPreload PrivacySandboxAttestationsPreloaded \
    resources/accessibility; do
  if [ -d "$build/$directory" ]; then
    mkdir -p "$app/$(dirname "$directory")"
    cp -r "$build/$directory" "$app/$directory"
  fi
done
mv "$app/chrome" "$app/lithium"
strip "$app/lithium" "$app/chrome_crashpad_handler" "$app"/*.so*
# Only used where the kernel does not let ordinary users create namespaces.
cp "$build/chrome_sandbox" "$app/chrome-sandbox"
strip "$app/chrome-sandbox"

cat > "$package/usr/bin/lithium" <<'EOF'
#!/bin/sh
# Windows are matched to their icon by the name of the desktop entry.
export CHROME_DESKTOP=lithium.desktop
exec /usr/lib/lithium/lithium "$@"
EOF

cat > "$package/usr/share/applications/lithium.desktop" <<'EOF'
[Desktop Entry]
Version=1.0
Type=Application
Name=Lithium
GenericName=Web Browser
Comment=Browse the web
Exec=/usr/bin/lithium %U
Icon=lithium
Terminal=false
StartupNotify=true
StartupWMClass=lithium
Categories=Network;WebBrowser;
MimeType=text/html;application/xhtml+xml;x-scheme-handler/http;x-scheme-handler/https;application/pdf;image/webp;image/svg+xml;
Actions=new-window;new-private-window;

[Desktop Action new-window]
Name=New Window
Exec=/usr/bin/lithium

[Desktop Action new-private-window]
Name=New Incognito Window
Exec=/usr/bin/lithium --incognito
EOF

for size in 16 24 32 48 64 128 256; do
  icon=$source/chrome/app/theme/chromium/product_logo_$size.png
  [ -f "$icon" ] || continue
  mkdir -p "$package/usr/share/icons/hicolor/${size}x$size/apps"
  cp "$icon" "$package/usr/share/icons/hicolor/${size}x$size/apps/lithium.png"
done

{
  cat "$source/LICENSE"
  printf '\nThe container engine is from the Brave browser and under the Mozilla Public\n'
  printf 'License 2.0. Its source is in src/brave of the Lithium repository.\n\n'
  cat "$root/src/brave/LICENSE"
} > "$package/usr/share/doc/lithium/copyright"

# Packages that contain the libraries the program needs. Some have another name
# since Debian 13 and Ubuntu 24.04.
declare -A owner=(
  [libasound.so.2]='libasound2t64 | libasound2'
  [libatk-1.0.so.0]='libatk1.0-0t64 | libatk1.0-0'
  [libatk-bridge-2.0.so.0]='libatk-bridge2.0-0t64 | libatk-bridge2.0-0'
  [libatspi.so.0]='libatspi2.0-0t64 | libatspi2.0-0'
  [libcairo.so.2]='libcairo2' [libcups.so.2]='libcups2t64 | libcups2'
  [libcurl.so.4]='libcurl4t64 | libcurl4'
  [libdbus-1.so.3]='libdbus-1-3' [libexpat.so.1]='libexpat1'
  [libdrm.so.2]='libdrm2'
  [libgbm.so.1]='libgbm1' [libgcc_s.so.1]='libgcc-s1'
  [libgio-2.0.so.0]='libglib2.0-0t64 | libglib2.0-0'
  [libglib-2.0.so.0]='libglib2.0-0t64 | libglib2.0-0'
  [libgobject-2.0.so.0]='libglib2.0-0t64 | libglib2.0-0'
  [libnspr4.so]='libnspr4' [libnss3.so]='libnss3' [libnssutil3.so]='libnss3'
  [libsmime3.so]='libnss3' [libpango-1.0.so.0]='libpango-1.0-0'
  [libudev.so.1]='libudev1' [libX11.so.6]='libx11-6' [libxcb.so.1]='libxcb1'
  [libXcomposite.so.1]='libxcomposite1' [libXdamage.so.1]='libxdamage1'
  [libXext.so.6]='libxext6' [libXfixes.so.3]='libxfixes3'
  [libxkbcommon.so.0]='libxkbcommon0' [libXrandr.so.2]='libxrandr2'
  [libXtst.so.6]='libxtst6' [libXi.so.6]='libxi6'
)
depends='libc6 (>= 2.31), libgtk-3-0t64 | libgtk-3-0, ca-certificates, xdg-utils'
needed=$(objdump -p "$app/lithium" "$app/chrome_crashpad_handler" \
  | awk '$1 == "NEEDED" { print $2 }' | sort -u)
for library in $needed; do
  case $library in
    ld-linux*|libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*) continue ;;
  esac
  name=${owner[$library]:-}
  if [ -z "$name" ]; then
    echo "Unknown library $library: add its package to $0" >&2
    exit 1
  fi
  case ", $depends," in *", $name,"*) ;; *) depends+=", $name" ;; esac
done

find "$package" -type d -exec chmod 755 {} +
find "$package" -type f -exec chmod 644 {} +
chmod 755 "$package/usr/bin/lithium" "$app/lithium" \
  "$app/chrome_crashpad_handler"
chmod 4755 "$app/chrome-sandbox"

cat > "$package/DEBIAN/control" <<EOF
Package: lithium
Version: $version
Section: web
Priority: optional
Architecture: amd64
Maintainer: The Lithium Authors <lithium@localhost>
Installed-Size: $(du -sk "$package/usr" | cut -f1)
Depends: $depends
Recommends: fonts-liberation, libu2f-udev
Provides: www-browser
Description: Chromium with containers and workspaces
 Lithium is a web browser based on Chromium. Containers keep the cookies and
 other data of websites apart, and workspaces keep sets of tabs apart. Tabs and
 address bar take little space.
EOF

dpkg-deb --root-owner-group -Zxz --build "$package" "$output"
dpkg-deb --info "$output"
