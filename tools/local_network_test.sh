#!/bin/bash
# Checks on a Mac when macOS asks for access to the local network, and whether
# Lithium is then listed in System Settings > Privacy & Security.
#
# Usage: tools/local_network_test.sh <Lithium.dmg> <output directory> <mode>
#            [<delay>] [main|other]
#   start: only the start, everything as it ships
#   allow: like start, and "Allow" is clicked
#   page: a page on the local network is opened
#   udp, tcp, browse: the browser process itself uses the local network
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; dmg="$1"; out="$2"; mode="$3"; delay="${4:-3}"; thread="${5:-main}"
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
  --env LN_MODE="$mode" \
  --env LN_DELAY="$delay" --env LN_THREAD="$thread" --env LN_GATEWAY="$gateway" --args \
  --user-data-dir=/tmp/ln --no-first-run --no-default-browser-check \
  --use-mock-keychain "$url"
pictures() {  # pictures <from second> <to second>
  for t in $(seq "$1" 10 "$2"); do
    while [ "$SECONDS" -lt "$t" ]; do sleep 1; done
    shot "at-$(printf %03d "$t")"
  done
}
start=$SECONDS; echo "started at $start s"
for round in $([ "$mode" = allow ] && echo 1 2 3 4 5 || echo 1 2 3); do
  pictures $((SECONDS / 10 * 10 + 10)) $((SECONDS / 10 * 10 + 70))
  [ "$mode" = allow ] || continue
  osascript -l JavaScript -e 'ObjC.import("CoreGraphics");
    for (const type of [5, 1, 2]) {
      $.CGEventPost(0, $.CGEventCreateMouseEvent($(), type, {x: 1018, y: 414}, 0));
      delay(0.3);
    }'
  sleep 3; listed "after click $round"
done
listed after
limit 20 open "x-apple.systempreferences:com.apple.settings.PrivacySecurity.extension?Privacy_LocalNetwork"
pictures $((SECONDS / 10 * 10 + 20)) $((SECONDS / 10 * 10 + 90))
limit 90 sudo log show --last 6m --style compact --predicate '(eventMessage CONTAINS "LNTEST") OR (eventMessage CONTAINS[c] "lithium" AND (process == "nehelper" OR process == "nesessionmanager" OR process == "UserNotificationCenter")) OR (process == "nehelper" AND (eventMessage CONTAINS[c] "local network" OR eventMessage CONTAINS[c] "alert" OR eventMessage CONTAINS[c] "prompt"))' 2>/dev/null |
  cut -c1-260 | awk '{k=$0; sub(/^[^ ]+ [^ ]+ /,"",k)} !seen[k]++' | grep -v "cache\|installed notif\|Removing" | head -60
