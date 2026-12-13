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

# Let the system give SDL its controller mapping (PortMaster / EmulationStation):
# SDL's built-in layout has A/B and X/Y the other way round, so without this the
# face buttons come out swapped. Build it in a subshell: sourcing control.txt also
# rewrites LD_LIBRARY_PATH and SDL_VIDEODRIVER, and a leaked
# SDL_VIDEODRIVER=wayland blacks out the KMS launch. Only the two SDL controller
# variables are brought back. Kept in step with NxNow-KMS.worker.sh.
if [ -z "$SDL_GAMECONTROLLERCONFIG" ]; then
  for folder in /storage/roms/ports/PortMaster /storage/games-internal/roms/ports/PortMaster \
      /roms/ports/PortMaster /userdata/roms/ports/PortMaster \
      /opt/system/Tools/PortMaster /opt/tools/PortMaster \
      "${XDG_DATA_HOME:-$HOME/.local/share}/PortMaster"; do
    [ -f "$folder/control.txt" ] || continue
    envfile=/tmp/nxnow-controller.env
    (
      controlfolder="$folder"
      . "$folder/control.txt" > /dev/null 2>&1
      get_controls > /dev/null 2>&1
      [ -n "$sdl_controllerconfig" ] && printf 'export SDL_GAMECONTROLLERCONFIG=%q\n' "$sdl_controllerconfig"
      [ -n "$SDL_GAMECONTROLLERCONFIG_FILE" ] && printf 'export SDL_GAMECONTROLLERCONFIG_FILE=%q\n' "$SDL_GAMECONTROLLERCONFIG_FILE"
    ) > "$envfile" 2>/dev/null
    [ -s "$envfile" ] && . "$envfile"
    rm -f "$envfile"
    break
  done
fi

# The game may have been killed with the CPU/GPU clock capped: put the system's
# own values back once it has stopped. NxNow restores them itself on a clean exit;
# this is the hard-kill safety net (kept in step with NxNow-KMS.worker.sh).
restore_power_clocks() {
    [ -f /tmp/nxnow-power-clocks.bak ] || return 0
    while IFS="$(printf '\t')" read -r path value; do
        [ -n "$path" ] && [ -w "$path" ] && printf '%s' "$value" > "$path"
    done < /tmp/nxnow-power-clocks.bak
    rm -f /tmp/nxnow-power-clocks.bak
}

: "${XDG_RUNTIME_DIR:=/var/run/0-runtime-dir}"
: "${WAYLAND_DISPLAY:=wayland-1}"
: "${SDL_VIDEODRIVER:=wayland}"
: "${SDL_AUDIODRIVER:=pulseaudio}"
export XDG_RUNTIME_DIR WAYLAND_DISPLAY SDL_VIDEODRIVER SDL_AUDIODRIVER

./NxNow >> "$DIR/nxnow.log" 2>&1
restore_power_clocks