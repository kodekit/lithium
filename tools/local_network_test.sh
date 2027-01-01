#!/bin/bash
# Checks on a Mac that macOS asks for access to the local network, and that
# Lithium is listed in System Settings > Privacy & Security > Local Network.
#
# Usage: tools/local_network_test.sh <Lithium.dmg> <output directory>
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; dmg="$1"; out="$2"; mkdir -p "$out"
app=/Applications/Lithium.app

listed() { echo "-- $1"; sudo python3 "$here/local_network_entries.py" lithium chrome; }
install_app() {
  hdiutil attach "$dmg" -nobrowse -readonly -mountpoint /tmp/lithium-dmg >/dev/null
  sudo rm -rf "$app"
  ditto /tmp/lithium-dmg/Lithium.app "$app"
  hdiutil detach /tmp/lithium-dmg -force >/dev/null
}
shot() { screencapture -x "$out/$1.png"; }
# macOS has no timeout command.
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; }

# See launch_test.sh: on a fresh Mac at GitHub the browser may hang without this.
clang -arch x86_64 -dynamiclib -framework AppKit -o /tmp/no_sharing.dylib \
  "$(dirname "$0")/tests/no_sharing_services.m"
codesign --sign - /tmp/no_sharing.dylib
install_app
echo "== identity"
find "$app" -path "*MacOS/*" -type f -exec dwarfdump --uuid {} \;
codesign -dvvv -r- "$app" 2>&1 | grep -E "Identifier|CDHash=|Signature|designated|TeamId"
gateway="$(route -n get default | awk '/gateway/{print $2}')"
echo "== gateway $gateway"; ifconfig | grep "inet "

sudo defaults read com.apple.network.local-network 2>&1 | head
listed before
echo "from the shell: $(curl -s -m 6 -o /dev/null -w '%{errormsg}' "http://$gateway:81/")"

run() {  # run <name> <app> <url>
  rm -f /tmp/net.json
  open -na "$2" --env DYLD_INSERT_LIBRARIES=/tmp/no_sharing.dylib --args \
    --user-data-dir="/tmp/ln-$1" --no-first-run --no-default-browser-check \
    --use-mock-keychain --log-net-log=/tmp/net.json "$3"
  sleep 15; shot "$1"; sleep 10; shot "$1-later"; listed "$1"
  pkill -f "user-data-dir=/tmp/ln-$1"; sleep 3
  echo "$1: $(grep -o '"net_error":-[0-9]*' /tmp/net.json | sort | uniq -c | tr '\n' ' ')"
}
run lithium-start "$app" about:blank
run lithium-gateway "$app" "http://$gateway:81/"
run chrome-start "/Applications/Google Chrome.app" about:blank
run chrome-gateway "/Applications/Google Chrome.app" "http://$gateway:81/"
run lithium-mdns "$app" "http://printer.local/"
run chrome-mdns "/Applications/Google Chrome.app" "http://printer.local/"
open "x-apple.systempreferences:com.apple.settings.PrivacySecurity.extension?Privacy_LocalNetwork"
sleep 25; shot settings
limit 60 sudo log show --last 5m --style compact --predicate '(eventMessage CONTAINS[c] "lithium" OR eventMessage CONTAINS[c] "chrome") AND (process == "nehelper" OR process == "nesessionmanager" OR process == "UserNotificationCenter")' 2>/dev/null | grep -v "cache\|^ \|^)" | cut -c1-300 | head -60
