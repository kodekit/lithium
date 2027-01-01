#!/bin/bash
# Checks on a Mac that macOS asks for access to the local network, and that
# Lithium is listed in System Settings > Privacy & Security > Local Network.
#
# Usage: tools/local_network_test.sh <Lithium.dmg> <output directory>
set -uo pipefail
dmg="$1"; out="$2"; mkdir -p "$out"
store=/Library/Preferences/com.apple.networkextension.plist
app=/Applications/Lithium.app

install_app() {
  hdiutil attach "$dmg" -nobrowse -readonly -mountpoint /tmp/lithium-dmg >/dev/null
  sudo rm -rf "$app"
  ditto /tmp/lithium-dmg/Lithium.app "$app"
  hdiutil detach /tmp/lithium-dmg -force >/dev/null
}
shot() { screencapture -x "$out/$1.png"; }
listed() {
  echo "-- $1: entries for Lithium in the system's list"
  sudo plutil -convert xml1 -o - "$store" 2>/dev/null | grep -i -n "lithium" | sort | uniq -c
}
# macOS has no timeout command.
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; }
answer() {  # Presses a button of the system's question.
  limit 20 osascript -e "tell application \"System Events\" to tell process \"UserNotificationCenter\" to click button \"$1\" of window 1" 2>&1
}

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

run() {  # run <name> <url>
  open -na "$app" --env DYLD_INSERT_LIBRARIES=/tmp/no_sharing.dylib --args --user-data-dir=/tmp/ln-profile --no-first-run \
    --no-default-browser-check --use-mock-keychain --remote-debugging-port=9333 "$2"
  for s in 3 12 30; do
    sleep $(( s == 3 ? 3 : s == 12 ? 9 : 18 )); shot "$1-${s}s"
    echo "$1 after ${s}s: $(curl -s -m 5 localhost:9333/json | grep '"title"' | tr -d '\n')"
  done
  listed "$1"
}
run start about:blank
pkill -x Lithium; sleep 2
run gateway "http://$gateway:81/"
open "x-apple.systempreferences:com.apple.settings.PrivacySecurity.extension?Privacy_LocalNetwork"
sleep 8; shot settings
answer Allow; sleep 4; shot answered; listed answered
pkill -x Lithium; sleep 2
run again "http://$gateway:81/"
limit 60 sudo log show --last 4m --style compact --predicate 'eventMessage CONTAINS[c] "lithium" AND (process == "nehelper" OR process == "nesessionmanager" OR process == "UserNotificationCenter" OR process == "networkserviceproxy")' 2>/dev/null | cut -c1-260 | tail -40
