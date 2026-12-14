# NxNow v0.2k — New controller shortcuts and the purple keyboard in the menus

## What's new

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

- Anbernic handhelds with the Allwinner H700 chip running **Knulli** (RG35XX Plus, H and SP, RG34XX, RG40XX H/V, RG CubeXX, RG28XX…) get their own build: **NxNow-Knulli.zip**, a port for the **Ports** list, with its picture and description.
- **It has not been tested on a handheld yet.** Your feedback is welcome in the issues, with the `nxnow/log.txt` file of the port.
- Everything of v0.2k is there: the purple keyboard (the only keyboard on the handheld), the **Start + Select** shortcuts, **D-pad as left stick**, the network bars and the 8 languages.
- The H700 decodes the video with its processor: the stream starts in the **Safe** profile (720p, 30 FPS, 8 Mbit/s). 5 GHz Wi-Fi is recommended.
- **Settings › Quit NxNow** returns to Knulli.

**The purple keyboard in the menus**

- The searches of the library and the catalog open the purple keyboard, for the controller or your fingers, as in LunaONE and LunaNX.
- The library filters as you type. Press **+** (**Menu**) or the keyboard's **Search** key: the keyboard closes and the first game found is selected, ready to be chosen with the controller. **−** (**View**), **B** on an empty search, or **Back** on a TV remote also close it.
- On phones, tablets and TVs, turning off **Settings › Advanced options › Virtual keyboard** brings back the system keyboard.

## From v0.2j

- **Your network in the top bar, on phones, tablets and TVs.** Before, the top bar of the library showed grey bars and a dash on iPhone, iPad, Android and Google TV. It now shows **Wi-Fi**, **LAN** (cable), or the mobile network (**5G**, **4G**…), with the signal's bars.
- **On Android and Google TV**, the bars show the Wi-Fi or mobile signal strength.
- **On iPhone and iPad**, Apple gives apps no signal strength. NxNow reads the bars from iOS's own status bar. If your iOS version doesn't provide them, only the network's name is shown.
- Switch and Switch 2 are unchanged. Their files are rebuilt as 0.2.9.

## From v0.2i

**On every device**

- **The purple keyboard.** **+ and −** (**Menu + View**; **ZR + R3** in v0.2i) opens NxNow's own keyboard over the game. On Switch and Switch 2, it replaces the Switch keyboard. Move with the D-pad or the left stick. **A** types, **B** deletes, **X** adds a space, **Y** switches capitals and **L3** shows the symbols (@#&). **+** (**Menu**) sends Enter and **−** (**View**) closes it. In World of Warcraft, the same shortcut opens the chat with the keyboard: **+** sends your message and **−** cancels it.
- **Your game's layout.** Only the characters your game's keyboard layout can type are shown, so an AZERTY game gets an AZERTY keyboard.
- **Size and opacity in the game.** **L / R** (**LB / RB**) change its opacity and **ZL / ZR** (**LT / RT**) its size. They are also in **Settings › Advanced options › Virtual keyboard** and are kept for next time.
- **Type with your fingers.** On a touchscreen, and on the Switch in handheld mode, a key types as soon as your finger lands on it. Hold the line of text or the keyboard's edge for **3 seconds** (a purple bar fills), then drag it anywhere: it stays there.
- **World of Warcraft follows your setting.** A/B and X/Y are no longer swapped by force in WoW. **Button mapping** on Switch, and **Swap A/B and X/Y** on phones, tablets and TVs, now decide in every game, WoW included. The right choice depends on your controller.

**On iPhone, iPad and Android phones and tablets**

- **A nicer touch-controller editor.** Hold the controller button at the top of the screen: a purple window sets the size and opacity of each control with sliders and round − / + buttons, and the selected control is outlined in purple.
- **The window stays put.** It no longer moves when you change the size. Hold it for 3 seconds to move it, and set its own size and opacity with the buttons around **This window**.
- **The keyboard button's opacity setting is gone**: the keyboard has its own size and opacity instead.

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
3. Start NxNow from the home screen. It installs over v0.2j and keeps your account and settings.

**Android phones and tablets (Android 7.0 or later)**

1. Download **NxNow-Android.apk** below on your phone or tablet.
2. Open it, allow your browser or file app to install apps when Android asks, then tap **Install**. If Play Protect warns you, choose **Install anyway**.
3. Your account and settings are kept when you install over v0.2j.

The same file holds the 64-bit and the 32-bit version: Android installs the right one.

**iPhone and iPad (iOS 15 or later)**

1. Download **NxNow-iOS.ipa** below.
2. Install it with **AltStore** or **Sideloadly**, which sign it with your own Apple ID. With a free Apple ID, refresh it every 7 days.
3. Your account and settings are kept when you install over v0.2j.

**Knulli: Anbernic H700 handhelds (experimental, untested)**

1. Download **NxNow-Knulli.zip** below.
2. Unzip it into the **ports** folder of your Knulli card (**/userdata/roms/ports**, or **\\\\KNULLI\\share\\roms\\ports** over the network): you get **NxNow.sh**, **nxnow** and **images**. Or copy the zip into PortMaster's **autoinstall** folder and start PortMaster.
3. In Knulli, open **Game settings › Update gamelists**, then start **NxNow** from **Ports**. Its picture and description are added the first time it starts. Your account and settings stay in **/userdata/system/.config/nxnow** when you update.

**Release name: v0.2k. The application identifies this release as 0.2.10 on every device.**

The matching application source is available from this release's source-code downloads (tag v0.2.10). The FFmpeg source archive of the Switch NROs is attached below; the FFmpeg sources of the iPhone, iPad, Android and Knulli versions are in the source code (`third_party/mobile/`). Every version now includes the purple keyboard of LunaONE, and the iPhone, iPad and Android versions its touch controller; all are distributed under GPL-3.0 (see NOTICE.md).

Thank you for your feedback. Have fun!

— KazaR-RooT

## Integrity

SHA-256:

```
06b08d0a3507122acdd9405afc5c6950f9d0edba7e7f8d947a294ac84f57a34c  NxNow-iOS.ipa
7d5952e763ab33b60ae7edee296d43f6888b5ac5db1c75d376ba12d227d8193a  NxNow-Android.apk
c1571b7e2714466aa0592a7044e6e0010792396d8246a4112542a3a5fbebc687  NxNow.nro
4e2ebaa0c2a3c530288497bad6b76b9586f61019dd32a14924e443d5b9ce971b  NxNow-Switch2.nro
2a8d3d36c054f47fe799bc07e639c640e6405adb38084687d5871c3347875663  NxNow-Knulli.zip
```
