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
restore() {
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

# NXNOW_KMS_TIMEOUT is only used by the on-device smoke test.
if [ -n "$NXNOW_KMS_TIMEOUT" ]; then
    timeout "$NXNOW_KMS_TIMEOUT" "$DIR/NxNow" >> "$DIR/nxnow.log" 2>&1
else
    "$DIR/NxNow" >> "$DIR/nxnow.log" 2>&1
fi