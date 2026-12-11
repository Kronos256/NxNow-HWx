#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deploy the NxNow KNULLI build to a device over SSH/SCP.
#
#   NXNOW_DEVICE=root@192.168.1.177 scripts/linux/stage_device.sh
#
# Environment:
#   NXNOW_DEVICE     required, ssh target, e.g. root@192.168.1.177
#   NXNOW_SSH_OPTS   optional extra options passed to ssh and scp
#   NXNOW_BINARY     local binary
#                    (default R:\Opencode\NxNowHWx\build\linux\build\NxNow)
#   NXNOW_RESOURCES  local resources/ tree (default: this repo's resources/)
#   NXNOW_PORT_DIR   remote port directory (default /storage/roms/ports/NxNow-HWx)
#
# No password or host key is embedded here: use NXNOW_SSH_OPTS (e.g. -i key) or
# an ssh agent / ~/.ssh/config entry for the target.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

: "${NXNOW_DEVICE:?stage_device: set NXNOW_DEVICE, e.g. root@192.168.1.177}"
: "${NXNOW_SSH_OPTS:=}"
: "${NXNOW_BINARY:=R:\\Opencode\\NxNowHWx\\build\\linux\\build\\NxNow}"
: "${NXNOW_RESOURCES:=$script_dir/../../resources}"
: "${NXNOW_PORT_DIR:=/storage/roms/ports/NxNow-HWx}"

launcher_src=$script_dir/NxNow-HWx.sh
launcher_dst=$(dirname -- "$NXNOW_PORT_DIR")/NxNow-HWx.sh

[ -f "$NXNOW_BINARY" ] || { echo "stage_device: binary not found: $NXNOW_BINARY" >&2; exit 1; }
[ -d "$NXNOW_RESOURCES" ] || { echo "stage_device: resources not found: $NXNOW_RESOURCES" >&2; exit 1; }
[ -f "$launcher_src" ] || { echo "stage_device: launcher not found: $launcher_src" >&2; exit 1; }

echo "stage_device: deploying to $NXNOW_DEVICE:$NXNOW_PORT_DIR"

# Remote paths are quoted so spaces survive the remote shell.
ssh $NXNOW_SSH_OPTS "$NXNOW_DEVICE" \
  "mkdir -p '$NXNOW_PORT_DIR' && rm -rf '$NXNOW_PORT_DIR/resources'"

scp -r $NXNOW_SSH_OPTS "$NXNOW_RESOURCES" \
  "$NXNOW_DEVICE:'$NXNOW_PORT_DIR/resources'"

# The mobile build injects Mozilla's CA list as certs/cacert.pem; do the same.
ca_bundle=$(ls "$script_dir"/../../third_party/mobile/cacert-*.pem 2>/dev/null | sort | tail -n 1 || true)
if [ -n "${ca_bundle:-}" ]; then
  ssh $NXNOW_SSH_OPTS "$NXNOW_DEVICE" "mkdir -p '$NXNOW_PORT_DIR/resources/certs'"
  scp $NXNOW_SSH_OPTS "$ca_bundle" \
    "$NXNOW_DEVICE:'$NXNOW_PORT_DIR/resources/certs/cacert.pem'"
else
  echo "stage_device: no third_party/mobile/cacert-*.pem, HTTPS will fail" >&2
fi
scp $NXNOW_SSH_OPTS "$NXNOW_BINARY" \
  "$NXNOW_DEVICE:'$NXNOW_PORT_DIR/NxNow'"
scp $NXNOW_SSH_OPTS "$launcher_src" \
  "$NXNOW_DEVICE:'$launcher_dst'"

ssh $NXNOW_SSH_OPTS "$NXNOW_DEVICE" \
  "chmod +x '$NXNOW_PORT_DIR/NxNow' '$launcher_dst'"

# Compare the deployed binary with the local one.
if command -v md5sum >/dev/null 2>&1; then
  local_md5=$(md5sum -- "$NXNOW_BINARY" | cut -d' ' -f1)
elif command -v md5 >/dev/null 2>&1; then
  local_md5=$(md5 -q "$NXNOW_BINARY")
else
  echo "stage_device: no md5sum/md5 on this host, skipping verification" >&2
  echo "stage_device: done"
  exit 0
fi

remote_md5=$(ssh $NXNOW_SSH_OPTS "$NXNOW_DEVICE" \
  "md5sum '$NXNOW_PORT_DIR/NxNow'" | cut -d' ' -f1)

echo "stage_device: local  md5 $local_md5"
echo "stage_device: device md5 $remote_md5"
if [ "$local_md5" = "$remote_md5" ]; then
  echo "stage_device: OK, binary verified"
else
  echo "stage_device: FAIL, deployed md5 differs from local" >&2
  exit 1
fi
