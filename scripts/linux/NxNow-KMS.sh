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
# The worker lives inside the app folder (not in Ports), so EmulationStation
# does not show it as a separate entry the user could press by mistake.
# Run the worker with bash: it needs an EXIT trap that fires on SIGTERM, which
# a plain /bin/sh may not honor. ExecStopPost is a last-resort restore even if
# the worker is SIGKILLed (e.g. systemd's stop timeout).
systemd-run --unit="$UNIT" --collect --quiet \
  --property=ExecStopPost="/bin/systemctl start kwin.service essway.service" \
  /bin/bash "$HERE/NxNow-HWx/NxNow-KMS.worker.sh"

exit 0