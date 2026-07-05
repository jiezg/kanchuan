#!/bin/bash
export DISPLAY=:0
CPID=$(pgrep -x cimbar_gui)
echo "cimbar PID: $CPID"
echo "=== 窗口列表 ==="
for wid in $(xdotool search --pid $CPID 2>/dev/null); do
    NAME=$(xdotool getwindowname $wid 2>/dev/null)
    GEO=$(xdotool getwindowgeometry $wid 2>/dev/null | grep -E "Position|Geometry")
    echo "Window $wid: name='$NAME'"
    echo "$GEO"
done
echo "=== weston 最新 ==="
tail -3 /mnt/wslg/weston.log
