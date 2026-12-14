# NxNow v0.3 — The menus follow your buttons, and a clearer project page

## What's new

**Swap A/B and X/Y, in the menus too (every device)**

- **Settings › Swap A/B and X/Y** (on Switch, **Button mapping › Xbox mapping**) used to swap the buttons only in your games. It now swaps them in NxNow's menus too: with it on, the button printed **B** confirms and **A** goes back, and **X** and **Y** trade places.
- The purple keyboard follows it everywhere, in the searches of the menus and in the game, also on Switch. Its legend names the buttons that type, delete, add a space and switch capitals.
- A TV remote keeps its keys: **OK** still confirms and **Back** still goes back.
- Off by default: nothing changes if you never turned it on.

**A clearer project page**

- The README now says what NxNow is, which file to download for your device, how to install it and how to play, without the long list of updates.
- Every version's changes are in **CHANGELOG.md**.

## From v0.2l

**Picture format: fill the screen (iPhone, iPad, Android, Knulli)**

- The game is streamed in 16:9. On a screen of another shape (a long phone, an iPad, the 4:3 screen of a Knulli handheld), NxNow showed the whole picture with black bars, and nothing else.
- **Settings › Picture format** now offers three choices: **Whole picture (black bars)**, the default; **Stretched (full screen)**, the whole picture a little distorted; **Zoomed (full screen)**, the edges cut.
- Touch on the picture follows the format you choose.

**Select shortcuts for controllers without sticks (every device)**

Two new settings in **Settings › Advanced options**, off by default:

- **Select + L1 / R1** click the left and right sticks (**L3 / R3**), for a handheld or a pad that has no sticks to press.
- **Select + D-pad** gives the game the real D-pad while **D-pad as left stick** is on. Until now, turning that setting on left the game without its D-pad.

Their names follow the controller in hand:

| Controller | Stick clicks | Real D-pad |
| --- | --- | --- |
| Xbox | **View + LB / RB** | **View + D-pad** |
| PlayStation | **Share** (**Create**) **+ L1 / R1** | **Share** (**Create**) **+ D-pad** |
| Switch, Switch 2 | **− + L / R** | **− + D-pad** |
| Other controllers, Knulli | **Select + L1 / R1** | **Select + D-pad** |

- A quick **Select** alone still reaches the game, when you let it go. Held longer, or with another button, it goes through as usual.
- **Start + Select** stays NxNow's shortcut: the purple keyboard, or the exit when held for 5 seconds.

**Knulli: fixed and tested on an RG35XX Plus**

- The **NxNow-Knulli.zip** first published with v0.2k did not start: Knulli's card refused the name of its data folder. Download the new zip and unzip it over the old one. Your account and settings are kept.
- **540p by default.** The H700 decodes the video with its processor: the stream starts in the **Handheld** profile (540p, 30 FPS, 5 Mbit/s), which an RG35XX Plus decodes at 30 FPS with about a quarter of its processor. **Smooth** is 540p at 60 FPS; 720p and 1080p stay in Settings for handhelds that can decode them. A first start at 1080p is moved to 540p once.
- **A**, **B**, **X** and **Y** follow the letters printed on the handheld, as in Knulli's menus.
- **Settings › Interface size** (up to 150 %) makes the text bigger on the small screen.
- The top bar shows the Wi-Fi signal.
- **Settings › Picture format** and the **Select** shortcuts above fill the 4:3 screen and replace the missing sticks.
- **Settings › Quit NxNow** returns to Knulli.

Older changes are listed in [CHANGELOG.md](https://github.com/kazar-root/NxNow/blob/main/CHANGELOG.md).

## Installation / update

**Switch, Switch OLED and Switch Lite**

1. Download **NxNow.nro** below.
2. Replace the existing NRO in **sdmc:/switch/NXNow/**, keeping your account data and settings.
3. Start hbmenu in **application mode** by holding **R** while launching an installed game, then open NxNow.

**Nintendo Switch 2**

1. Download **NxNow-Switch2.nro** below.
2. Copy it to **sdmc:/switch/NXNow/NxNow.nro**, replacing the old file. Keep only one NxNow NRO in that folder.
3. Start NxNow from the Homebrew Menu. Your account and settings are kept.

**Google TV and Android TV**

1. Copy **NxNow-Android.apk** to the TV, for example with a USB drive and a file manager, or with an app such as *Send Files to TV* or *Downloader*.
2. Open it and allow that app to install unknown apps when asked.
3. Start NxNow from the home screen. It installs over an older version and keeps your account and settings.

**Android phones and tablets (Android 7.0 or later)**

1. Download **NxNow-Android.apk** below on your phone or tablet.
2. Open it, allow your browser or file app to install apps when Android asks, then tap **Install**. If Play Protect warns you, choose **Install anyway**.
3. Your account and settings are kept when you install over an older version.

The same file holds the 64-bit and the 32-bit version: Android installs the right one.

**iPhone and iPad (iOS 15 or later)**

1. Download **NxNow-iOS.ipa** below.
2. Install it with **AltStore** or **Sideloadly**, which sign it with your own Apple ID. With a free Apple ID, refresh it every 7 days.
3. Your account and settings are kept when you install over an older version.

**Knulli: Anbernic H700 handhelds (experimental, tested on an RG35XX Plus)**

1. Download **NxNow-Knulli.zip** below.
2. Unzip it into the **ports** folder of your Knulli card (**/userdata/roms/ports**, or **\\\\KNULLI\\share\\roms\\ports** over the network): you get **NxNow.sh**, **nxnow** and **images**. Or copy the zip into PortMaster's **autoinstall** folder and start PortMaster.
3. In Knulli, open **Game settings › Update gamelists**, then start **NxNow** from **Ports**. Its picture and description are added the first time it starts. Your account and settings stay in **/userdata/system/.config/nxnow** when you update.

**Release name: v0.3. The application identifies this release as 0.3.0 on every device.**

The matching application source is available from this release's source-code downloads (tag v0.3.0). The FFmpeg source archive of the Switch NROs is attached below; the FFmpeg sources of the iPhone, iPad, Android and Knulli versions are in the source code (`third_party/mobile/`). Every version now includes the purple keyboard of LunaONE, and the iPhone, iPad and Android versions its touch controller; all are distributed under GPL-3.0 (see NOTICE.md).

Thank you for your feedback. Have fun!

— KazaR-RooT

## Integrity

SHA-256:

```
564bbf2fd45ffe53b52f929a4e164d73628a88308c3d9b120e27363b3412a49b  NxNow-iOS.ipa
a75804332742405ddfba070bc528fb63708662d471b3e9b8038a82cc0d394738  NxNow-Android.apk
935937bbd370e57bfaca30a518c791c6c83321b6709d644467ed21efa3d3303e  NxNow.nro
08780791138106c86848d340daedecc548da89395e89fd3154c704742b367f39  NxNow-Switch2.nro
62931db90e51db96e571de175ea32b160f356ed44194f8d12eda40fc0d4e1da1  NxNow-Knulli.zip
```
