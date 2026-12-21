# NxNow for Knulli (experimental)

GeForce NOW cloud gaming on Anbernic H700 handhelds running Knulli (RG35XX
Plus, RG35XX H, RG35XX SP, RG34XX, RG40XX H/V, RG CubeXX, RG28XX…): play the PC
games you own on Steam, Epic Games, Ubisoft Connect, Xbox and more, streamed
from NVIDIA's servers.

**Experimental:** this build has been tested on an RG35XX Plus only. Your
feedback is welcome on https://github.com/kazar-root/NxNow/issues (attach
`nxnow/log.txt` and the logs in `/userdata/system/.config/nxnow/sdmc/switch/NXNow/`).

You need a GeForce NOW account (free or paid) and Wi-Fi, 5 GHz if your
handheld has it.

## Install

**By hand (simplest).** Unzip `NxNow-Knulli.zip` into the `ports` folder of
your Knulli card (`/userdata/roms/ports`, over the network: `\\KNULLI\share\roms\ports`).
You get `ports/NxNow.sh`, `ports/nxnow/` and `ports/images/`. In Knulli, open
**Game settings › Update gamelists**: NxNow appears in **Ports**. Its picture
and description are added the first time you start it (and shown from the next
list update).

**With PortMaster.** Copy `NxNow-Knulli.zip` into PortMaster's `autoinstall`
folder (usually `/userdata/system/.local/share/PortMaster/autoinstall`), then
start PortMaster: it installs NxNow with its picture and description.

## Use

- Sign in from **Settings**: a code to enter on your phone.
- **Start + Select** together: the purple keyboard in a game. **Hold Start +
  Select** for 5 seconds: leave the game. **L1 + R1 + Select**: performance
  HUD. **L3 + R3** (if your handheld has sticks): mouse mode.
- No sticks? **Settings › Advanced options › D-pad as left stick** gives the
  game the D-pad as its left stick. In the same place, turn on **Select + L1 /
  R1** to click the sticks (L3 / R3), and **Select + D-pad** to send the real
  D-pad while it is the left stick. A quick Select alone still reaches the game.
- **Settings › Picture format**: the whole picture with black bars, or the full
  screen, stretched or zoomed (the sides cut).
- **Settings › Quit NxNow** (at the bottom) returns to Knulli.
- The stream starts in the **Handheld** profile (540p, 30 FPS, 5 Mbit/s): the
  H700 decodes the video with its processor and its screen is 640 x 480.
  **Smooth** (540p, 60 FPS) is next if it keeps up; 720p and 1080p stay in
  Settings for handhelds that can decode them.

Your account and settings stay in `/userdata/system/.config/nxnow`, kept when
NxNow is updated.

## Licence

NxNow is free software under the GPL-3.0 (`LICENSE.txt`, `NOTICE.md`). It is
not affiliated with NVIDIA. GeForce NOW is a trademark of NVIDIA Corporation.
