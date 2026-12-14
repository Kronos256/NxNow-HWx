# NxNow v0.3b — The right stick on A, B, X and Y

## What's new

**Select + A / B / X / Y: the right stick (every device)**

For a handheld or a controller without a right stick, such as an Anbernic or a Super Nintendo style pad: a new setting in **Settings › Advanced options**, off by default.

- Hold **Select** and press **A**, **B**, **X** or **Y**: the right stick is pushed toward that button's place on the controller. Two buttons side by side make a diagonal.
- **Select** only has to be down when you press the button: that button then stays the stick until you let it go.

| Controller | Up | Down | Left | Right |
| --- | --- | --- | --- | --- |
| Switch, Switch 2, Knulli handhelds | **X** | **B** | **Y** | **A** |
| Xbox | **Y** | **A** | **X** | **B** |
| PlayStation | **△** | **✕** | **□** | **○** |

- The name of **Select** follows the controller in hand: **View** on Xbox, **Share** (**Create**) on PlayStation, **−** on Switch.
- A quick **Select** alone still reaches the game, and **Start + Select** stays NxNow's shortcut, as with the other **Select** shortcuts (**Select + L1 / R1**: L3 / R3; **Select + D-pad**: the real D-pad).

## From v0.3

- **Swap A/B and X/Y** (on Switch, **Button mapping › Xbox mapping**) applies to NxNow's menus and to the purple keyboard too, not only to your games. A TV remote keeps its **OK** and **Back** keys.
- The README says what NxNow is, which file to download and how to install it; every version's changes are in **CHANGELOG.md**.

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

**Release name: v0.3b. The application identifies this release as 0.3.1 on every device.**

The matching application source is available from this release's source-code downloads (tag v0.3.1). The FFmpeg source archive of the Switch NROs is attached below; the FFmpeg sources of the iPhone, iPad, Android and Knulli versions are in the source code (`third_party/mobile/`). Every version now includes the purple keyboard of LunaONE, and the iPhone, iPad and Android versions its touch controller; all are distributed under GPL-3.0 (see NOTICE.md).

Thank you for your feedback. Have fun!

— KazaR-RooT

## Integrity

SHA-256:

```
bb96cafd589ba533567e77915526a5d3cc6c888fadd347753a8155f234ea44e0  NxNow-iOS.ipa
4474fee59182e7240471e079fca677983fce5faaf8d86c8862aa4e8555c4c76d  NxNow-Android.apk
d9972a0c47ccd8c50a75ea09952ef4625fbc9fa0c1b99bd5ae9686a8d530ad46  NxNow.nro
7faabf3809435fe609e7a2b78289f6d35c1c1302e730e46c05e9c58cba72913f  NxNow-Switch2.nro
2c03c2d02453d5f462a6766091bcf3d17f0fc05ac57a335fe88e09db6b37556b  NxNow-Knulli.zip
```
