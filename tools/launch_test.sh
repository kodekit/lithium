#!/bin/bash
# Installs Lithium from a disk image and checks that it starts and loads a page
# in a container. The screenshots show the layout.
# Usage: tools/launch_test.sh <disk image> <directory for logs and screenshots>
set -euo pipefail

image=$1
output=$2
port=9333
mkdir -p "$output"
output=$(cd "$output" && pwd)
work=$(mktemp -d)

hdiutil attach "$image" -nobrowse -readonly -mountpoint "$work/image"
cp -R "$work/image/Lithium.app" "$work/"
hdiutil detach "$work/image"

app="$work/Lithium.app"
codesign --verify --deep --strict "$app"
lipo -archs "$app/Contents/MacOS/Lithium"

echo '<title>Lithium launch test</title><h1>It works</h1>' > "$work/page.html"
pid=
trap 'kill -9 $pid 2>/dev/null || true' EXIT

# macOS has no timeout command.
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; }
step() { echo "$(date +%T) $*"; }
fail() {
  step "FAILED: $*"
  # Where the browser hangs, if it does.
  limit 60 sample "$pid" 5 -file "$output/sample.txt" > /dev/null 2>&1 || true
  tail -50 "$output/$name.log"
  exit 1
}
answers() { curl -sf -m 30 "http://127.0.0.1:$port/json/list" > "$output/tabs.json"; }

# start <name for the log> <program> <argument>...
start() {
  name=$1
  local program=$2 loaded=
  shift 2
  "$program" --user-data-dir="$work/$name" --no-first-run \
    --no-default-browser-check --use-mock-keychain \
    --remote-debugging-port=$port "$@" "file://$work/page.html" \
    > "$output/$name.log" 2>&1 &
  pid=$!
  local end=$((SECONDS + 150))
  while [ $SECONDS -lt $end ]; do
    kill -0 $pid || fail 'the browser is gone'
    if answers && grep -q 'Lithium launch test' "$output/tabs.json"; then
      loaded=1
      break
    fi
    sleep 2
  done
  [ -n "$loaded" ] || fail 'the page did not load in time'
  step "$name: the page is loaded"
}
open_page() {
  curl -sf -m 30 -X PUT "http://127.0.0.1:$port/json/new?$1" > /dev/null
}

# macOS opens the menus of a program by itself, to learn what is in them. The
# Share menu of every Chromium then asks for the sharing services and their
# icons. On a fresh Mac at GitHub the icon service may not answer, and the
# browser hangs with it. So first ask the same without any browser.
sharing() {
  limit "$1" osascript -l JavaScript -e 'ObjC.import("AppKit");
    const url = $.NSURL.URLWithString("https://google.com");
    const all = $.NSSharingService.sharingServicesForItems($.NSArray.arrayWithObject(url));
    for (let i = 0; i < all.count; i++) all.objectAtIndex(i).image;
    "sharing services: " + all.count'
}
ready=
for attempt in 1 2 3 4 5; do
  step "ask macOS for the sharing services, attempt $attempt"
  if sharing 60; then ready=1; break; fi
  step 'macOS does not answer, without any browser'
  sudo killall iconservicesagent iconservicesd 2>/dev/null || true
  sleep 10
done
[ -n "$ready" ] || step 'going on anyway'

lithium="$app/Contents/MacOS/Lithium"
start pages "$lithium" --container=Work
curl -sf -m 10 "http://127.0.0.1:$port/json/version" | tee "$output/version.json"
for page in chrome://version chrome://settings chrome://newtab; do
  step "open $page"
  open_page "$page" || fail "$page did not open"
  sleep 4
done
# Still there, and not just for a moment?
sleep 20
kill -0 $pid || fail 'Lithium is gone'
answers || fail 'Lithium does not answer any more'
step 'quit'
kill $pid
for _ in $(seq 20); do kill -0 $pid 2>/dev/null || break; sleep 1; done
kill -0 $pid 2>/dev/null && fail 'Lithium does not quit'
step 'Lithium starts, loads pages and quits.'

step 'containers'
LITHIUM_TEST_DIR="$output" limit 400 python3 \
  "$(dirname "$0")/tests/containers.py" "$lithium"

# Screenshots come last, because they make macOS look at the menus again.
# Chrome shows whether a hang is Lithium's own.
start screenshot "$lithium" --container=Work
for page in chrome://settings chrome://newtab; do open_page "$page" || true; done
sleep 5
limit 20 screencapture -x "$output/lithium.png" || echo 'No screenshot possible'
sleep 5
answers && step 'Lithium answers after a screenshot' ||
  step 'Lithium hangs after a screenshot'
kill -9 $pid
sleep 2
chrome='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
if [ -x "$chrome" ]; then
  start chrome "$chrome"
  sleep 5
  limit 20 screencapture -x "$output/chrome.png" || echo 'No screenshot possible'
  sleep 5
  answers && step 'Chrome answers after a screenshot' ||
    step 'Chrome hangs after a screenshot'
fi
