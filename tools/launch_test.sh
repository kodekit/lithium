#!/bin/bash
# Installs Lithium from a disk image and checks that it starts and loads a page
# in a container. The screenshots show the layout.
# Usage: tools/launch_test.sh <disk image> <directory for logs and screenshots>
set -euo pipefail

image=$1
output=$2
port=9333
mkdir -p "$output"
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

for _ in $(seq 60); do
  if curl -sf "http://127.0.0.1:$port/json/list" > "$output/tabs.json" &&
     grep -q 'Lithium launch test' "$output/tabs.json"; then
    curl -sf "http://127.0.0.1:$port/json/version" | tee "$output/version.json"
    sleep 5
    screencapture -x "$output/container.png" || echo 'No screenshot possible'
    curl -sf -X PUT "http://127.0.0.1:$port/json/new?chrome://version" > /dev/null
    sleep 3
    screencapture -x "$output/new-tab.png" || true
    # Still there, and not just for a moment?
    kill -0 $pid
    echo 'Lithium starts and loads a page.'
    exit 0
  fi
  kill -0 $pid
  sleep 2
done
echo 'The page did not load in time.'
tail -50 "$output/lithium.log"
exit 1
