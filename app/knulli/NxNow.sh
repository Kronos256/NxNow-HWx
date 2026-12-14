#!/bin/bash
# NxNow @NXNOW_VERSION@ for Knulli: GeForce NOW on Anbernic H700 handhelds.
# https://github.com/KazaR-RooT/NxNow
#
# Goes in roms/ports with the nxnow folder. PortMaster, when installed, gives
# the controller mapping of the handheld; NxNow starts without it too.

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then
    controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
    controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
    controlfolder="$XDG_DATA_HOME/PortMaster"
else
    controlfolder="/roms/ports/PortMaster"
fi

if [ -f "$controlfolder/control.txt" ]; then
    source "$controlfolder/control.txt"
    [ -f "$controlfolder/mod_${CFW_NAME}.txt" ] && source "$controlfolder/mod_${CFW_NAME}.txt"
    get_controls
fi

PORTDIR="$(cd "$(dirname "$0")" && pwd)"
GAMEDIR="$PORTDIR/nxnow"
cd "$GAMEDIR" || exit 1

# The picture and the description in the Ports list, when NxNow was copied
# by hand (PortMaster adds them itself from gameinfo.xml).
registered=0
if command -v python3 >/dev/null 2>&1 && python3 "$GAMEDIR/register-gamelist.py" "$PORTDIR"; then
    registered=1
fi

# The handheld's controls, as PortMaster maps them (otherwise Knulli's own).
if [ -n "$sdl_controllerconfig" ]; then
    export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
fi
# Account, settings and logs: /userdata/system/.config/nxnow, kept when NxNow
# is updated or reinstalled.
export NXNOW_HOME="${NXNOW_HOME:-${HOME:-/userdata/system}/.config/nxnow}"

chmod +x "$GAMEDIR/nxnow" 2>/dev/null
"$GAMEDIR/nxnow" >"$GAMEDIR/log.txt" 2>&1
status=$?

# EmulationStation reads the Ports list again, with NxNow's picture.
if [ "$registered" = 1 ] && command -v curl >/dev/null 2>&1; then
    (sleep 2; curl -s -m 5 "http://127.0.0.1:1234/reloadgames" >/dev/null 2>&1) &
fi

if type pm_finish >/dev/null 2>&1; then
    pm_finish
fi
exit $status
