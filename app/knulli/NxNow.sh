#!/bin/bash
# NxNow @NXNOW_VERSION@ for Knulli: GeForce NOW on Anbernic H700 handhelds.
# https://github.com/KazaR-RooT/NxNow
#
# Goes in roms/ports with the nxnow folder (and images). Then update the games
# list: NxNow appears in Ports with its picture and description.

PORTDIR="$(cd "$(dirname "$0")" && pwd)"
GAMEDIR="$PORTDIR/nxnow"
cd "$GAMEDIR" || exit 1
chmod +x "$GAMEDIR/nxnow" 2>/dev/null

# Knulli usually gives the built-in controls to SDL. Otherwise PortMaster,
# when installed, knows them.
portmaster=no
if [ -z "$SDL_GAMECONTROLLERCONFIG" ]; then
    for folder in /opt/system/Tools/PortMaster /opt/tools/PortMaster \
        "${XDG_DATA_HOME:-$HOME/.local/share}/PortMaster" /userdata/roms/ports/PortMaster /roms/ports/PortMaster; do
        if [ -f "$folder/control.txt" ]; then
            controlfolder="$folder"
            . "$folder/control.txt" >/dev/null 2>&1
            get_controls >/dev/null 2>&1
            portmaster=yes
            break
        fi
    done
    if [ -n "$sdl_controllerconfig" ]; then
        export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
    fi
    cd "$GAMEDIR" || exit 1
fi

# Account, settings and logs: /userdata/system/.config/nxnow, kept when NxNow
# is updated or reinstalled.
export NXNOW_HOME="${NXNOW_HOME:-${HOME:-/userdata/system}/.config/nxnow}"

# The picture and the description in the Ports list: NxNow.sh's entry in
# EmulationStation's gamelist.xml, written before the game and again after it.
# EmulationStation keeps its own copy of the list: after a game it first saves
# its entry (the play count changed), without the picture, then reads the
# file. So the entry is written again and the list reloaded, until a reload
# leaves it in place (at most four rounds). The steps go to gamelist.log.
if command -v python3 >/dev/null 2>&1; then
    python3 "$GAMEDIR/register-gamelist.py" "$PORTDIR"
    echo "$(date) before the game: $? (0 written, 1 already there)" >>"$GAMEDIR/gamelist.log"
fi

{
    echo "NxNow @NXNOW_VERSION@, $(date)"
    echo "PortMaster: $portmaster; controls given: $([ -n "$SDL_GAMECONTROLLERCONFIG" ] && echo yes || echo no)"
} >"$GAMEDIR/log.txt"
"$GAMEDIR/nxnow" >>"$GAMEDIR/log.txt" 2>&1
status=$?
echo "exit status: $status" >>"$GAMEDIR/log.txt"

later='sleep 5
  round=0
  while [ $round -lt 4 ]; do
    round=$((round + 1))
    python3 "$1/register-gamelist.py" "$2"
    result=$?
    echo "$(date) after the game, round $round: $result (0 written, 1 already there)"
    if [ $round -gt 1 ] && [ $result = 1 ]; then echo "$(date) the entry stayed after the reload"; exit 0; fi
    reloaded=no
    for host in 127.0.0.1 localhost; do
      if curl -s -f -m 5 "http://$host:1234/reloadgames" >/dev/null 2>&1; then reloaded=yes; break; fi
    done
    echo "$(date) list reloaded: $reloaded"
    [ $reloaded = yes ] || exit 0
    sleep 6
  done'
if command -v python3 >/dev/null 2>&1; then
    if command -v setsid >/dev/null 2>&1; then
        ( setsid sh -c "$later" sh "$GAMEDIR" "$PORTDIR" >>"$GAMEDIR/gamelist.log" 2>&1 & )
    else
        ( sh -c "$later" sh "$GAMEDIR" "$PORTDIR" >>"$GAMEDIR/gamelist.log" 2>&1 & )
    fi
fi

if [ "$portmaster" = yes ] && type pm_finish >/dev/null 2>&1; then
    pm_finish >/dev/null 2>&1
fi
exit $status
