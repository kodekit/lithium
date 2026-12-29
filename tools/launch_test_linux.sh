#!/bin/bash
# Starts the installed package as an ordinary user, with the sandbox on, and
# checks that it loads a page in a container.
# Usage: tools/launch_test_linux.sh <directory for logs and screenshot>
set -euo pipefail

mkdir -p "$1"
output=$(realpath "$1")
port=9333
work=$(mktemp -d)
id tester > /dev/null 2>&1 || useradd -m tester
echo '<title>Lithium launch test</title><h1>It works</h1>' > "$work/page.html"
chmod -R a+rX "$work"

export DISPLAY=:99
Xvfb "$DISPLAY" -screen 0 1280x800x24 > /dev/null 2>&1 &
sleep 2
openbox > /dev/null 2>&1 &
su tester -c "DISPLAY=$DISPLAY lithium --no-first-run --password-store=basic \
  --remote-debugging-port=$port --user-data-dir=/home/tester/profile \
  --container=Work file://$work/page.html" > "$output/lithium.log" 2>&1 &

found=
for _ in $(seq 60); do
  if curl -sf "http://127.0.0.1:$port/json/list" > "$output/tabs.json" &&
      grep -q 'Lithium launch test' "$output/tabs.json"; then
    found=yes
    break
  fi
  sleep 1
done
sleep 3
import -window root "$output/screenshot.png" || true
if [ -z "$found" ]; then
  tail -50 "$output/lithium.log"
  exit 1
fi
echo 'Lithium started and loaded the page.'
