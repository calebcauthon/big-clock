#!/bin/bash
# Opens the built app, presses A, and checks that macOS says it's being kept awake.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p smoke
open "Big Clock.app"
sleep 8
pgrep -x big-clock
screencapture -x smoke/mac-normal.png
press() { osascript -e 'tell application "System Events" to tell process "big-clock"' -e 'set frontmost to true' -e 'keystroke "a"' -e 'end tell'; }
press
sleep 3
screencapture -x smoke/mac-awake.png
pmset -g assertions | grep 'Big Clock is keeping this Mac awake'
press
sleep 2
if pmset -g assertions | grep 'Big Clock is keeping'; then echo "Still held after turning it off"; exit 1; fi
pgrep -x big-clock
echo "Mac: keep awake turns on and off"
