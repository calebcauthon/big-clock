#!/bin/bash
# Opens the built app on a virtual screen, presses A, and checks that sleep is really held off.
# Runs as root, because a build machine has no logged-in desktop user.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p smoke
export VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json
python3 -I .github/smoke/saver.py > smoke/saver.log & SAVER=$!
./big-clock-linux/big-clock & APP=$!
trap 'kill $APP $SAVER 2>/dev/null || true' EXIT
WIN=$(timeout 30 xdotool search --sync --onlyvisible --name '^Big Clock$' | head -1)
sleep 3
import -window root smoke/linux-normal.png
xdotool windowfocus "$WIN"; xdotool key a
sleep 3
import -window root smoke/linux-awake.png
systemd-inhibit --list --no-legend | grep 'Big Clock'
grep 'screen held' smoke/saver.log
xdotool key a
sleep 2
if systemd-inhibit --list --no-legend | grep 'Big Clock'; then echo "Still held after turning it off"; exit 1; fi
kill -0 $APP
echo "Linux: keep awake turns on and off"
