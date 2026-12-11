#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# NxNow-HWx for KNULLI handhelds: NxNow (GeForce NOW) on the RK3566.
# Copy this file and the "NxNow-HWx" folder into the Ports folder of the SD
# card and update the games list: it appears under Ports.
#
# Like LunaONE's launcher, it lets the system give SDL its controller mapping
# (PortMaster / ROCKNIX's database); SDL's built-in layout has A/B and X/Y the
# other way round, so without this the face buttons are swapped.
HERE="$(cd "$(dirname "$0")" && pwd)"
DIR="$HERE/NxNow-HWx"
cd "$DIR" || exit 1
chmod +x ./NxNow 2>/dev/null

# Account, settings and logs stay in the folder, on the SD card.
export NXNOW_DATA_DIR="$DIR/data"
mkdir -p "$NXNOW_DATA_DIR"

if [ -z "$SDL_GAMECONTROLLERCONFIG" ]; then
  for folder in /opt/system/Tools/PortMaster /opt/tools/PortMaster \
      "${XDG_DATA_HOME:-$HOME/.local/share}/PortMaster" /userdata/roms/ports/PortMaster /roms/ports/PortMaster; do
    if [ -f "$folder/control.txt" ]; then
      . "$folder/control.txt" > /dev/null 2>&1
      get_controls > /dev/null 2>&1
      break
    fi
  done
fi

: "${XDG_RUNTIME_DIR:=/var/run/0-runtime-dir}"
: "${WAYLAND_DISPLAY:=wayland-1}"
: "${SDL_VIDEODRIVER:=wayland}"
: "${SDL_AUDIODRIVER:=pulseaudio}"
export XDG_RUNTIME_DIR WAYLAND_DISPLAY SDL_VIDEODRIVER SDL_AUDIODRIVER

./NxNow >> "$DIR/nxnow.log" 2>&1