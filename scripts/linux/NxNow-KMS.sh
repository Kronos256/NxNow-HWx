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
systemd-run --unit="$UNIT" --collect --quiet \
  /bin/sh "$HERE/NxNow-KMS.worker.sh"

exit 0