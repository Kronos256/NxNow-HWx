# NxNow v0.2l — Picture format, Select shortcuts for every controller, and Knulli fixed

## What's new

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

## From v0.2k

**The same shortcuts on every device**

| Switch, Switch 2 | Other controllers (iPhone, iPad, Android, TV) | Action |
| --- | --- | --- |
| **+ and −** together, then let go | **Menu + View** (**Start + Select**) | Open or close the purple keyboard (in World of Warcraft, the chat) |
| **Hold + and −** for 5 seconds | **Hold Menu + View** for 5 seconds | Leave the game and return to NxNow |
| **L + R + −** | **LB + RB + View** | Show or hide the performance HUD |

- With the keyboard open, **+** (**Menu**) alone sends and **−** (**View**) alone closes it, once let go. **L / R** (**LB / RB**) and **ZL / ZR** (**LT / RT**) alone still change its opacity and size.
- The four-button exit (**+ − ZL ZR**) and the 1.5-second hold on the touch controller are gone: hold **+ and −** (**Menu + View**) for 5 seconds, also on the touch controller.
- **R3 + ZR** no longer opens the keyboard: R3 reaches the game at once.
- PlayStation **Options + Share** (**Create**), and the **Start + Select** of any Bluetooth controller, work like **+ and −**.

**Controllers without sticks**

- On Android and Google TV, a Bluetooth pad with only a D-pad (Super Nintendo style) was taken for a TV remote: its Select went back instead of reaching the shortcuts. It is now a real controller. A remote stays a remote: it has no X, Y, LB or RB.
- **Settings › Advanced options › D-pad as left stick** (off by default): in a game, the D-pad moves the left stick, for every controller, on every device. The menus and the purple keyboard keep the D-pad.

**New: NxNow for Knulli (experimental)**

- Anbernic handhelds with the Allwinner H700 chip running **Knulli** (RG35XX Plus, H and SP, RG34XX, RG40XX H/V, RG CubeXX, RG28XX…) get their own build, **NxNow-Knulli.zip**, a port for the **Ports** list, with its picture and description. The zip first published with v0.2k did not start: v0.2l fixes it.

**The purple keyboard in the menus**

- The searches of the library and the catalog open the purple keyboard, for the controller or your fingers, as in LunaONE and LunaNX.
- The library filters as you type. Press **+** (**Menu**) or the keyboard's **Search** key: the keyboard closes and the first game found is selected, ready to be chosen with the controller. **−** (**View**), **B** on an empty search, or **Back** on a TV remote also close it.
- On phones, tablets and TVs, turning off **Settings › Advanced options › Virtual keyboard** brings back the system keyboard.

## From v0.2j

- **Your network in the top bar, on phones, tablets and TVs.** Before, the top bar of the library showed grey bars and a dash on iPhone, iPad, Android and Google TV. It now shows **Wi-Fi**, **LAN** (cable), or the mobile network (**5G**, **4G**…), with the signal's bars.
- **On Android and Google TV**, the bars show the Wi-Fi or mobile signal strength.
- **On iPhone and iPad**, Apple gives apps no signal strength. NxNow reads the bars from iOS's own status bar. If your iOS version doesn't provide them, only the network's name is shown.
- Switch and Switch 2 are unchanged. Their files are rebuilt as 0.2.9.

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
3. Start NxNow from the home screen. It installs over v0.2k and keeps your account and settings.

**Android phones and tablets (Android 7.0 or later)**

1. Download **NxNow-Android.apk** below on your phone or tablet.
2. Open it, allow your browser or file app to install apps when Android asks, then tap **Install**. If Play Protect warns you, choose **Install anyway**.
3. Your account and settings are kept when you install over v0.2k.

The same file holds the 64-bit and the 32-bit version: Android installs the right one.

**iPhone and iPad (iOS 15 or later)**

1. Download **NxNow-iOS.ipa** below.
2. Install it with **AltStore** or **Sideloadly**, which sign it with your own Apple ID. With a free Apple ID, refresh it every 7 days.
3. Your account and settings are kept when you install over v0.2k.

**Knulli: Anbernic H700 handhelds (experimental, tested on an RG35XX Plus)**

1. Download **NxNow-Knulli.zip** below.
2. Unzip it into the **ports** folder of your Knulli card (**/userdata/roms/ports**, or **\\\\KNULLI\\share\\roms\\ports** over the network): you get **NxNow.sh**, **nxnow** and **images**. Or copy the zip into PortMaster's **autoinstall** folder and start PortMaster.
3. In Knulli, open **Game settings › Update gamelists**, then start **NxNow** from **Ports**. Its picture and description are added the first time it starts. Your account and settings stay in **/userdata/system/.config/nxnow** when you update.

**Release name: v0.2l. The application identifies this release as 0.2.11 on every device.**

The matching application source is available from this release's source-code downloads (tag v0.2.11). The FFmpeg source archive of the Switch NROs is attached below; the FFmpeg sources of the iPhone, iPad, Android and Knulli versions are in the source code (`third_party/mobile/`). Every version now includes the purple keyboard of LunaONE, and the iPhone, iPad and Android versions its touch controller; all are distributed under GPL-3.0 (see NOTICE.md).

Thank you for your feedback. Have fun!

— KazaR-RooT

## Integrity

SHA-256:

```
3536e8faacc75ef608551db8907391557683a087815f4c162d26c7e28439768c  NxNow-iOS.ipa
5196b68cf9031699bb690fdd0ec679cbee54879ab44c66630932cffcea03d566  NxNow-Android.apk
c1999a235927ef053d8b0a95d4c23e27b2aeed114907538730ecf53166b9d99e  NxNow.nro
9cf0c6ee3c3ad891da6ffdf0acfab396967b8f7ecc871bc6a0a591b7e52c9c32  NxNow-Switch2.nro
eced5e9a14c5970323dcdbb90fd82d31f2b32e661abb87beaa3e97bab092b21c  NxNow-Knulli.zip
```
