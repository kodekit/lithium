#!/bin/bash
# Checks on a Mac when macOS asks for access to the local network, and whether
# Lithium is then listed in System Settings > Privacy & Security.
#
# Usage: tools/local_network_test.sh <Lithium.dmg> <output directory> <mode>
#   page: a page on the local network is opened; everything is as it ships
#   udp, tcp, browse: the browser process itself uses the local network
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; dmg="$1"; out="$2"; mode="$3"
mkdir -p "$out"
app=/Applications/Lithium.app
shot() { limit 10 screencapture -x "$out/$1.png"; }
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; }  # macOS has no timeout
listed() { echo "-- $1"; limit 10 sudo python3 "$here/local_network_entries.py" lithium; }

hdiutil attach "$dmg" -nobrowse -readonly -mountpoint /tmp/lithium-dmg >/dev/null
ditto /tmp/lithium-dmg/Lithium.app "$app"
hdiutil detach /tmp/lithium-dmg -force >/dev/null
# See launch_test.sh for no_sharing_services.m.
clang -arch x86_64 -dynamiclib -framework AppKit -o /tmp/test.dylib \
  "$here/tests/no_sharing_services.m" "$here/tests/local_network_request.m"
codesign --sign - /tmp/test.dylib
gateway="$(route -n get default | awk '/gateway/{print $2}')"
url=about:blank; [ "$mode" = page ] && url="http://$gateway:81/"

limit 20 open -na "$app" --env DYLD_INSERT_LIBRARIES=/tmp/test.dylib \
  --env LN_MODE="$mode" --env LN_GATEWAY="$gateway" --args \
  --user-data-dir=/tmp/ln --no-first-run --no-default-browser-check \
  --use-mock-keychain "$url"
for t in 10 20 40 70; do
  while [ "$SECONDS" -lt "$t" ]; do sleep 1; done
  shot "at-$t"
done
listed after
limit 20 open "x-apple.systempreferences:com.apple.settings.PrivacySecurity.extension?Privacy_LocalNetwork"
sleep 15; shot settings-1; sleep 15; shot settings-2
limit 60 sudo log show --last 4m --style compact --predicate '(eventMessage CONTAINS "LNTEST") OR (eventMessage CONTAINS[c] "lithium" AND (process == "nehelper" OR process == "nesessionmanager" OR process == "UserNotificationCenter"))' 2>/dev/null |
  cut -c1-260 | awk '{k=$0; sub(/^[^ ]+ [^ ]+ /,"",k)} !seen[k]++' | head -60
