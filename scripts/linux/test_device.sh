#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run the deployed NxNow build headlessly on the device and pull the log back.
#
#   NXNOW_DEVICE=root@192.168.1.177 scripts/linux/test_device.sh
#
# A small runner is copied to /tmp and started with es-run, which stops
# EmulationStation so the app can own the display. There is no snapshot aid in
# NxNow, so the captured log IS the verification (there is no screenshot).
#
# Environment (same as stage_device.sh):
#   NXNOW_DEVICE     required, ssh target, e.g. root@192.168.1.177
#   NXNOW_SSH_OPTS   optional extra options passed to ssh and scp
#   NXNOW_PORT_DIR   remote port directory (default /storage/roms/ports/NxNow-HWx)
#
# No password or host key is embedded: use NXNOW_SSH_OPTS or an ssh agent.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

: "${NXNOW_DEVICE:?test_device: set NXNOW_DEVICE, e.g. root@192.168.1.177}"
: "${NXNOW_SSH_OPTS:=}"
: "${NXNOW_PORT_DIR:=/storage/roms/ports/NxNow-HWx}"

log_remote=$NXNOW_PORT_DIR/nxnow_test.log
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
runner_local=$work/nxnow_run.sh
log_local=$work/nxnow_test.log

# The runner executes on the device. Paths are quoted so spaces survive the
# remote shell; runtime variables are escaped to stay unexpanded here.
cat > "$runner_local" <<EOF
#!/bin/sh
cd '$NXNOW_PORT_DIR' || exit 1
export NXNOW_DATA_DIR='$NXNOW_PORT_DIR/data'
mkdir -p "\$NXNOW_DATA_DIR"
: "\${XDG_RUNTIME_DIR:=/var/run/0-runtime-dir}"
: "\${WAYLAND_DISPLAY:=wayland-1}"
: "\${SDL_VIDEODRIVER:=wayland}"
: "\${SDL_AUDIODRIVER:=pulseaudio}"
export XDG_RUNTIME_DIR WAYLAND_DISPLAY SDL_VIDEODRIVER SDL_AUDIODRIVER
echo "nxnow_run: starting \$0" > '$log_remote'
timeout 30 ./NxNow >> '$log_remote' 2>&1
echo "nxnow_run: exit=\$?" >> '$log_remote'
EOF

echo "test_device: running on $NXNOW_DEVICE (log: $log_remote)"

scp $NXNOW_SSH_OPTS "$runner_local" "$NXNOW_DEVICE:'/tmp/nxnow_run.sh'"
ssh $NXNOW_SSH_OPTS "$NXNOW_DEVICE" "es-run sh /tmp/nxnow_run.sh"

if scp $NXNOW_SSH_OPTS "$NXNOW_DEVICE:'$log_remote'" "$log_local"; then
  echo "test_device: --- log tail ---"
  tail -n 40 "$log_local"
  echo "test_device: -----------------"
else
  echo "test_device: could not fetch $log_remote" >&2
  exit 1
fi

echo "test_device: no screenshot is taken; the log above is the verification"
