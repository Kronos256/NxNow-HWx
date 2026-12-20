<div align="center">

<img src="resources/icon/nxnow-logo-original.png" alt="NxNow logo" width="240" />

# NxNow

### Your PC games. Your console, your phone, your TV. Anywhere.

**An unofficial GeForce NOW client, made for controllers.**

**The best way to play WoW Forever on Nintendo Switch right now! Have fun!**

Nintendo Switch · Switch 2 · iPhone · iPad · Android · Google TV · Knulli handhelds

[**Download v0.3c**](https://github.com/kazar-root/NxNow/releases/latest) · [**What's new**](CHANGELOG.md) · [**FAQ & Tips**](FAQ.md) · [**Report an issue**](https://github.com/kazar-root/NxNow/issues)

</div>

---

## What is NxNow?

NxNow plays the PC games of your **GeForce NOW** account on devices that have no GeForce NOW app, or none made for a controller: **Nintendo Switch and Switch 2**, **Anbernic handhelds running Knulli**, and also **iPhone, iPad, Android and Google TV**. Games come from Steam, EA, Battle.net and the other stores GeForce NOW supports.

- **A console-style interface**, purple and made for the controller: your library, the catalog, favorites and search.
- **The purple keyboard** to type in games and launchers, with the controller or your fingers.
- **On phones and tablets**, an on-screen controller, plus mouse and touch modes for launchers.
- **Sign-in with a QR code or verification link**, a clear queue screen and an optional performance HUD.
- **8 languages**: English, French, Spanish, Italian, Polish, Russian, Ukrainian and Simplified Chinese.

> You need an NVIDIA account with GeForce NOW access, and the games in your own store accounts. NxNow does not include games or subscriptions.

## Which file do I need?

| Your device | Download | You also need |
| --- | --- | --- |
| Nintendo Switch, Switch OLED, Switch Lite | **`NxNow.nro`** | The Homebrew Menu (hbmenu) |
| Nintendo Switch 2 | **`NxNow-Switch2.nro`** | A Switch 2 homebrew environment, such as KaiHEN with the Homebrew Menu |
| iPhone, iPad (iOS 15 or later) | **`NxNow-iOS.ipa`** | AltStore or Sideloadly |
| Android phone or tablet, Google TV, Android TV (Android 7.0 or later) | **`NxNow-Android.apk`** | Nothing else |
| Anbernic handheld with the H700 chip, running Knulli (experimental) | **`NxNow-Knulli.zip`** | Knulli |

Every file is in the **[latest release](https://github.com/kazar-root/NxNow/releases/latest)**. An update installs over the previous version and keeps your account and settings.

## Install

### Nintendo Switch

1. Copy **`NxNow.nro`** to **`sdmc:/switch/NXNow/NxNow.nro`**.
2. Start the Homebrew Menu in **application mode** (hold **R** while launching an installed game), then open NxNow. Application mode gives NxNow the memory it needs to stream.

### Nintendo Switch 2

1. Copy **`NxNow-Switch2.nro`** to **`sdmc:/switch/NXNow/NxNow.nro`**. Keep only one NxNow NRO in that folder.
2. Start NxNow from the Homebrew Menu.

The Switch 2 version streams up to 1080p at 60 FPS. HOME Menu shortcuts are only available on Switch, Switch OLED and Switch Lite.

### iPhone and iPad

1. Install **`NxNow-iOS.ipa`** with **AltStore** or **Sideloadly**, which sign it with your own Apple ID.
2. With a free Apple ID, refresh it every 7 days.

### Android and Google TV

1. Open **`NxNow-Android.apk`** on the device. On a TV, copy it with a USB drive and a file manager, or with an app such as *Send Files to TV* or *Downloader*.
2. Allow the app you opened it with to install apps. If Play Protect warns you, choose **Install anyway**.

The same file works on phones, tablets, Google TV and Android TV. On a TV, the remote moves through the menus and you play with a Bluetooth controller; an Ethernet cable gives the steadiest picture.

### Knulli (Anbernic handhelds, experimental)

1. Unzip **`NxNow-Knulli.zip`** into the **`ports`** folder of your Knulli card (`/userdata/roms/ports`, or `\\KNULLI\share\roms\ports` over the network). You get `NxNow.sh`, `nxnow` and `images`. You can also put the zip in PortMaster's `autoinstall` folder.
2. In Knulli, open **Game settings › Update gamelists**, then start **NxNow** from **Ports**.

Tested on an **RG35XX Plus**, at 540p and 30 FPS. The other H700 models (RG35XX H and SP, RG34XX, RG40XX H/V, RG CubeXX, RG28XX…) are untested: your feedback is welcome in the [issues](https://github.com/kazar-root/NxNow/issues), with the port's `nxnow/log.txt` file. **Settings › Quit NxNow** returns to Knulli.

### Then sign in and play

1. In NxNow, select the profile icon and scan the QR code with your phone to sign in to NVIDIA, or enter the displayed code at the verification link. On iPhone, iPad and Android, select **Copy code** and **Open sign-in link**. On Google TV and Android TV, the remote can select these actions, and the QR code and link can also be used on another device.
2. Choose a game in your library or the catalog, pick the store where you own it, and play.

## Controls

### In-game shortcuts

| Switch | Other controllers | Action |
| --- | --- | --- |
| **+ and −** | **Menu + View** (**Start + Select**) | Open or close the purple keyboard (in World of Warcraft, the chat) |
| **Hold + and −** for 5 seconds | **Hold Menu + View** for 5 seconds | Leave the game |
| **L + R + −** | **LB + RB + View** | Show or hide the performance HUD |
| **L3 + R3** | **L3 + R3** | Switch between gamepad and mouse & keyboard modes |

In mouse & keyboard mode, the left stick moves the pointer, **ZR / ZL** (**RT / LT**) click, the D-pad gives the arrow keys and **−** (**View**) is Escape.

### The purple keyboard

| Switch | Other controllers | Action |
| --- | --- | --- |
| **D-pad** or **left stick** | **D-pad** or **left stick** | Move between keys |
| **A** / **B** | **A** / **B** | Type / delete |
| **X** / **Y** | **X** / **Y** | Space / capitals |
| **L3** | **L3** | Symbols (@#&) |
| **+** / **−** alone | **Menu** / **View** alone | Send Enter / close |
| **L / R** alone | **LB / RB** alone | Opacity |
| **ZL / ZR** alone | **LT / RT** alone | Size |

On a touchscreen, and on the Switch in handheld mode, tap the keys. Hold the line of text or the keyboard's edge for 3 seconds, then drag, to move it.

### On a touchscreen

On iPhone, iPad and Android phones and tablets, the on-screen controller appears once the game is on screen, and steps aside while a controller is connected.

| On screen | Action |
| --- | --- |
| **Controller button** (top) | Show or hide the on-screen controller |
| **Hold the controller button** | Move, resize or hide each control |
| **ABC** | Open or close the purple keyboard |
| **Mouse** | The left stick moves the pointer, **RT / LT** click, and a tap clicks where you touch |
| **Touch** | The whole screen clicks where you touch, for launchers and sign-in screens |
| **Hold Menu + View** (5 seconds) | Leave the game |

## Settings worth knowing

- **Quality profiles.** Choose a profile in **Settings** or from a game's **Next stream** panel. Advanced options set the resolution, frame rate, bitrate, codec and server. They apply to your next game.
- **Swap A/B and X/Y** (on Switch, **Button mapping**). It swaps the buttons in the menus, on the purple keyboard and in your games, to match your controller.
- **Controllers and handhelds without sticks** (**Settings › Advanced options**). **D-pad as left stick** moves the left stick with the D-pad. **Select + L1 / R1** click the sticks (L3 / R3), **Select + D-pad** gives the game the real D-pad, and **Select + A / B / X / Y** push the right stick toward the button's place (top: up, bottom: down, left, right).
- **Picture format** (iPhone, iPad, Android, Knulli). Show the whole picture with black bars, **stretched** to fill the screen, or **zoomed** with the edges cut.
- **Languages.** The interface follows your device's language or your choice, and NxNow asks GeForce NOW for the same language in games when they support it.

### Microphone

Turn on **Settings › Advanced options › Controls & audio › Microphone**, save, then choose the default microphone in your game's voice-chat options. On Switch, connect a headset to the console; on a phone, tablet or TV, allow NxNow to use the microphone when asked.

## Screenshots

<table>
<tr>
<td align="center"><img src="docs/screenshots/v0.2e/library-world-of-warcraft.jpg" alt="NxNow library with the new cloud logo and World of Warcraft selected" width="390" /><br /><strong>Your library and the new cloud logo</strong></td>
<td align="center"><img src="docs/screenshots/v0.2e/library-diablo-immortal.jpg" alt="Second library page with Diablo Immortal, favorites and paging controls" width="390" /><br /><strong>Browse games, favorites and library pages</strong></td>
</tr>
<tr>
<td align="center"><img src="docs/screenshots/v0.2e/game-details.jpg" alt="World of Warcraft details with Play, HOME shortcut and next-stream settings" width="390" /><br /><strong>Game details and your next streaming profile</strong></td>
<td align="center"><img src="docs/screenshots/v0.2e/launching-cloud-rig.jpg" alt="NxNow requesting a cloud rig with queue and connection progress" width="390" /><br /><strong>Follow the cloud-rig launch and connection</strong></td>
</tr>
<tr>
<td align="center"><img src="docs/screenshots/v0.2e/interface-languages.jpg" alt="NxNow interface-language selector on a Nintendo Switch" width="390" /><br /><strong>Choose the interface language</strong></td>
<td align="center"><img src="docs/screenshots/v0.2e/settings.jpg" alt="NxNow advanced settings for game language, remembered graphics, server location and button mapping" width="390" /><br /><strong>Adjust game preferences and controls</strong></td>
</tr>
</table>

<img src="docs/screenshots/v0.2e/in-game-chat-performance.jpg" alt="World of Warcraft gameplay with hello world typed in chat and the NxNow FPS, bitrate, ping, battery and input-mode HUD" width="780" />

## Help

- **[FAQ & Tips](FAQ.md)**: signing in to Steam, EA and Battle.net, typing in games, 60 FPS, connection tips, controllers without sticks, Knulli.
- **[What's new](CHANGELOG.md)**: every version's changes.
- **[Report an issue](https://github.com/kazar-root/NxNow/issues)**: include your NxNow version, device, game and store, and the steps to reproduce. Never share passwords, access tokens, session files or console keys.

## A project made with passion

NxNow is an independent community project, created by **[KazaR-RooT](https://github.com/kazar-root)**. This is an early release, and your feedback can help make it even better. If you enjoy the app, consider leaving a ⭐ on GitHub or sharing your experience!

Found a bug or have a suggestion? [Open an issue](https://github.com/kazar-root/NxNow/issues). Please include your NxNow version, game, storefront, and steps to reproduce, but never share passwords, access tokens, session files, or console keys.

## Another project: LunaNX 🌙

If you like NxNow, you might also enjoy **[LunaNX](https://github.com/kazar-root/LunaNX)** — my other Nintendo Switch cloud gaming homebrew project, focused on **Amazon Luna**.

**Two different cloud gaming experiences, one shared ambition:** bringing more of the games you love to Nintendo Switch, with interfaces designed specifically for the console.

[**Explore LunaNX on GitHub**](https://github.com/kazar-root/LunaNX)

---

## Acknowledgements & credits

A very special thank-you to **[Blade-Punisher and SwitchNOW](https://github.com/Blade-Punisher/SwitchNOW)**. Without that project, I might never have been inspired to build NxNow.

Thank you to **[XITRIX](https://github.com/XITRIX)**, whose Moonlight-Switch and Borealis work brought Switch 2 support (Vulkan rendering, SDL3 window, Switch 2 input), and to **Zak Thompson**, whose Switch 2 port of LunaNX is the basis of the NxNow Switch 2 build.

My thanks also go to the developers of **OpenNOW / OpenCloudGaming** and the open-source communities and maintainers behind **devkitPro, libnx, Deko3D, Borealis, SDL, FFmpeg, and libpeer**. Their work and contributions make projects like this possible. All applicable original authorship and copyright notices must be preserved.

And of course, thank you to everyone who tests NxNow, shares feedback, reports bugs, and helps the project grow.

**— KazaR-RooT**

## Licenses & legal notices

NxNow is an **unofficial, independent homebrew application**. It is not affiliated with, endorsed by, or supported by **NVIDIA** or **Nintendo**. GeForce NOW, NVIDIA, Nintendo Switch, and all game titles, logos, and artwork are trademarks or property of their respective owners.

NxNow **does not include or grant games, game licenses, or GeForce NOW subscriptions**. A valid NVIDIA account and applicable service access, game entitlements, storefront accounts, and regional availability are required. Service behavior, queue times, and supported titles may change.

The application's MIT-licensed source code retains the [repository's MIT license](LICENSE), including the original copyright notices and notices for NxNow modifications. The iPhone, iPad and Android versions include the touch controller of my LunaONE project (`app/src/input/touch_gamepad.*`, `touch_pad_paint.hpp`), licensed under GPL-3.0-only: **those versions are distributed under GPL-3.0**. Third-party components remain subject to their respective licenses. The bundled FFmpeg build uses `--enable-gpl`; distribution of the combined NRO is subject to the corresponding GPL obligations. **Do not remove original third-party notices or assume the MIT license alone covers every distributed binary.**

Before redistribution, consult [NOTICE.md](NOTICE.md), the [third-party licenses](licenses/), [dependency documentation](docs/DEPENDENCIES.md), and any separate notices for the HOME shortcut installer at `tools/nxnow-forwarder-installer/`. Building the iPhone, iPad and Android versions is described in [docs/MOBILE.md](docs/MOBILE.md).
