#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Worker for NxNow-KMS: stop the kiosk, run NxNow under SDL KMSDRM with the
# 90-degree rotate path, then always restore KWin and EmulationStation.
set +e

# Define the restore path and install the traps BEFORE stopping the kiosk, so no
# window exists in which a signal leaves the compositor down. `restore` runs from
# the EXIT trap; TERM/INT/HUP are trapped explicitly and turned into a normal
# `exit`, because an EXIT-only trap is not run on those signals under every
# shell. The launcher also starts this script with bash for the same reason.
# The game may have been killed with the CPU/GPU clock capped: put the system's
# own values back before the kiosk returns. NxNow writes /tmp/nxnow-power-clocks.bak
# before it caps and removes it when it stops, so this is the hard-kill safety net.
restore_power_clocks() {
    [ -f /tmp/nxnow-power-clocks.bak ] || return 0
    while IFS="$(printf '\t')" read -r path value; do
        [ -n "$path" ] && [ -w "$path" ] && printf '%s' "$value" > "$path"
    done < /tmp/nxnow-power-clocks.bak
    rm -f /tmp/nxnow-power-clocks.bak
}

restore() {
    restore_power_clocks
    systemctl start kwin.service
    sleep 2
    systemctl start essway.service
}
trap restore EXIT
trap 'exit 130' INT TERM HUP

systemctl stop essway.service
systemctl stop kwin.service
sleep 1

DIR=/storage/roms/ports/NxNow-HWx
cd "$DIR" || exit 1

export NXNOW_DATA_DIR="$DIR/data"
export SDL_VIDEODRIVER=kmsdrm
export NXNOW_KMS_ROTATE=1
export XDG_RUNTIME_DIR=/var/run/0-runtime-dir
export SDL_AUDIODRIVER=pulseaudio
mkdir -p "$NXNOW_DATA_DIR"
chmod +x "$DIR/NxNow" 2>/dev/null

# Let the system give SDL its controller mapping (PortMaster / EmulationStation):
# SDL's built-in layout has A/B and X/Y the other way round, so without this the
# face buttons come out swapped. Build it in a subshell: sourcing control.txt also
# rewrites LD_LIBRARY_PATH and SDL_VIDEODRIVER, and a leaked
# SDL_VIDEODRIVER=wayland blacks out the KMS launch. Only the two SDL controller
# variables are brought back. The KMS unit starts without the kiosk's environment,
# so the mapping has to be built here. Kept in step with NxNow-HWx.sh.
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

# NXNOW_KMS_TIMEOUT is only used by the on-device smoke test.
if [ -n "$NXNOW_KMS_TIMEOUT" ]; then
    timeout "$NXNOW_KMS_TIMEOUT" "$DIR/NxNow" >> "$DIR/nxnow.log" 2>&1
else
    "$DIR/NxNow" >> "$DIR/nxnow.log" 2>&1
fi