#!/bin/bash
# Copyright (C) Zeal Ollama contributors
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
Xvfb "$DISPLAY" -screen 0 1366x850x24 -nolisten tcp &
for i in {1..100}; do
    xdotool getdisplaygeometry >/dev/null 2>&1 && break
    sleep .1
done
fluxbox >/tmp/fluxbox.log 2>&1 &
x11vnc -display "$DISPLAY" -forever -shared -localhost -nopw -rfbport 5900 >/tmp/x11vnc.log 2>&1 &
websockify --web=/usr/share/novnc 6080 localhost:5900 &
wait -n
