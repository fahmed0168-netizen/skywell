#!/bin/sh
# Runs the Windows exe under wine on a virtual display and captures gameplay screenshots.
set -e
pkill -f 'Xvfb :99' 2>/dev/null || true
sleep 1
rm -f /tmp/.X99-lock /tmp/.X11-unix/X99
export DISPLAY=:99
export PATH=/tmp/tc/wine-12.0-rc2-amd64-wow64/bin:$PATH
export WINEPREFIX=$HOME/wp
export WINEDEBUG=-all
export LIBGL_ALWAYS_SOFTWARE=1
Xvfb :99 -screen 0 1280x800x24 +extension GLX +render -noreset >/tmp/xvfb.log 2>&1 &
sleep 3
cd /home/sandbox/projects/skywell
mkdir -p /tmp/skyshots
rm -f /tmp/skyshots/*
timeout 100 wine build/SKYWELL.exe --shots 1 --shottarget "${1:-8}" --shotdir /tmp/skyshots \
  --cfg /tmp/sky.cfg --log /tmp/sky-shots.log 2>&1 | tail -4
echo "--- files ---"
ls /tmp/skyshots
echo "--- log ---"
grep -E '\[shot|\[gl\]|\[audio\]|FATAL' /tmp/sky-shots.log | head -25
