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
"$app/Contents/MacOS/Lithium" --user-data-dir="$work/profile" --no-first-run \
  --no-default-browser-check --use-mock-keychain \
  --remote-debugging-port=$port --container=Work \
  "file://$work/page.html" > "$output/lithium.log" 2>&1 &
pid=$!
trap 'kill $pid 2>/dev/null || true' EXIT

# macOS has no timeout command.
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; }
step() { echo "$(date +%T) $*"; }
fail() {
  step "FAILED: $*"
  # Where the browser hangs, if it does.
  limit 60 sample "$pid" 5 -file "$output/sample.txt" > /dev/null 2>&1 || true
  limit 20 screencapture -x "$output/failed.png" || true
  tail -50 "$output/lithium.log"
  exit 1
}

loaded=
for _ in $(seq 60); do
  kill -0 $pid || fail 'Lithium is gone'
  if curl -sf -m 10 "http://127.0.0.1:$port/json/list" > "$output/tabs.json" &&
     grep -q 'Lithium launch test' "$output/tabs.json"; then
    loaded=1
    break
  fi
  sleep 2
done
[ -n "$loaded" ] || fail 'the page did not load in time'
step 'the page is loaded'
curl -sf -m 10 "http://127.0.0.1:$port/json/version" | tee "$output/version.json"
sleep 5
step 'screenshot'
limit 20 screencapture -x "$output/container.png" || echo 'No screenshot possible'
for page in chrome://version chrome://settings chrome://newtab; do
  step "open $page"
  curl -sf -m 30 -X PUT "http://127.0.0.1:$port/json/new?$page" > /dev/null ||
    fail "$page did not open"
  sleep 4
  limit 20 screencapture -x "$output/${page#chrome://}.png" ||
    echo 'No screenshot possible'
done
# Still there, and not just for a moment?
kill -0 $pid || fail 'Lithium is gone'
curl -sf -m 10 "http://127.0.0.1:$port/json/list" > "$output/tabs.json" ||
  fail 'Lithium does not answer any more'
step 'quit'
kill $pid
for _ in $(seq 20); do kill -0 $pid 2>/dev/null || break; sleep 1; done
kill -0 $pid 2>/dev/null && fail 'Lithium does not quit'
step 'Lithium starts, loads pages and quits.'

step 'containers'
LITHIUM_TEST_DIR="$output" limit 400 python3 "$(dirname "$0")/tests/containers.py" \
  "$app/Contents/MacOS/Lithium"
