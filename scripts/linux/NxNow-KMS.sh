#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# NxNow-KMS for KNULLI/ROCKNIX handhelds: NxNow with direct KMS scanout, so
# the video bypasses the KWin compositor (one less GPU pass and no compositor
# vblank scheduling). The session runs in a transient systemd unit: stopping
# EmulationStation/KWin to take DRM master would otherwise kill a launcher that
# is a child of essway.service.
HERE="$(cd "$(dirname "$0")" && pwd)"
UNIT="nxnow-kms"

systemctl stop "${UNIT}.service" >/dev/null 2>&1
# --wait keeps this launcher alive as ES's child until the session ends, so ES
# does not react to a premature "port exited"; the worker runs in its own unit.
systemd-run --unit="$UNIT" --collect --wait --quiet \
  /bin/sh "$HERE/NxNow-KMS.worker.sh"

exit 0