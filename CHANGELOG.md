# NxNow changelog

What changed in each version of NxNow, newest first. Downloads are on the [Releases page](https://github.com/kazar-root/NxNow/releases).

## v0.3c (0.3.2)

- The sign-in screen shows the provider's verification link alongside the QR code. On iPhone, iPad and Android, copy the device code and open the link to paste it into the browser. On Google TV and Android TV, the remote can select both actions. A TV without a browser can use the QR code or the link and code on another device.

## v0.3b

- **The right stick on A, B, X and Y, for controllers and handhelds without one.** In **Settings › Advanced options** (off by default), **Select + A / B / X / Y** push the right stick toward the button's place: the top button pushes it up, the bottom one down, the left and right ones sideways, and two buttons side by side make a diagonal. It moves the camera on an Anbernic or a Super Nintendo style pad. The name of **Select** follows the controller in hand (**View**, **Share**, **−**), and a quick **Select** alone still reaches the game.

**The application identifies this release as 0.3.1 on every device.**

## v0.3

- **Swap A/B and X/Y now also applies to NxNow's menus**, on every device (on Switch: **Button mapping › Xbox mapping**). The purple keyboard follows it too, and its legend names the buttons that type, delete, add a space and switch capitals. A TV remote keeps its **OK** and **Back** keys.
- **A clearer project page.** The README now explains what NxNow is, which file to download and how to install it; the history of the versions moved to this file.

**The application identifies this release as 0.3.0 on every device.**

## v0.2l

- **Picture format: fill the screen.** On iPhone, iPad, Android and Knulli, **Settings › Picture format** shows the whole picture with black bars (by default), **stretched** to fill the screen, or **zoomed** with the edges cut. Touch on the picture follows the format.
- **Select shortcuts for controllers without sticks, on every device.** In **Settings › Advanced options** (off by default), **Select + L1 / R1** click the sticks (**L3 / R3**), and **Select + D-pad** gives the game the real D-pad while **D-pad as left stick** is on. Their names follow the controller in hand: **View + LB / RB** on Xbox, **Share** (**Create**) **+ L1 / R1** on PlayStation, **− + L / R** on Switch. A quick **Select** alone still reaches the game.
- **Knulli fixed and tested on an RG35XX Plus.** The first **`NxNow-Knulli.zip`** of v0.2k did not start; the new one does, at **540p and 30 FPS** by default (720p and 1080p stay in Settings). **A / B / X / Y** follow the printed letters, **Settings › Interface size** goes up to 150 %, and the top bar shows the Wi-Fi signal. See [Knulli](README.md#knulli-anbernic-handhelds-experimental).

**The application identifies this release as 0.2.11 on every device.**

## v0.2k

**New controller shortcuts, the same on every device.**

| Switch, Switch 2 | Other controllers (iPhone, iPad, Android, TV) | Action |
| --- | --- | --- |
| **+ and −** together, then let go | **Menu + View** (**Start + Select**) | Open or close the purple keyboard (in World of Warcraft, the chat) |
| **Hold + and −** for 5 seconds | **Hold Menu + View** for 5 seconds | Leave the game and return to NxNow |
| **L + R + −** | **LB + RB + View** | Show or hide the performance HUD |

- **The purple keyboard in the menus.** The searches of the library and the catalog now open the purple keyboard, for the controller or your fingers. The library filters as you type; press **+** (**Menu**) or the keyboard's **Search** key, and the first game found is selected, ready to be chosen with the controller.
- With the keyboard open, **+** (**Menu**) alone sends and **−** (**View**) alone closes it, once let go. In the menus, **B** on an empty search, or **Back** on a TV remote, closes it too.
- The four-button exit (**+ − ZL ZR**) and the 1.5-second hold on the touch controller are gone: hold **+ and −** (**Menu + View**) for 5 seconds instead, also on the touch controller.
- **Every controller's Start and Select.** PlayStation **Options + Share** (**Create**), and the **Start + Select** of any Bluetooth controller, work like **+ and −**.
- **Controllers without sticks.** On Android and Google TV, a Bluetooth pad with only a D-pad (Super Nintendo style) is now a real controller, no longer taken for a TV remote, so its **Start + Select** shortcuts work. The new **Settings › Advanced options › D-pad as left stick** gives the game its D-pad as the left stick; the menus and the purple keyboard keep the D-pad.
- **New: NxNow for Knulli (experimental).** Anbernic handhelds with the H700 chip running Knulli get their own build, **`NxNow-Knulli.zip`**: a port that appears in **Ports** with its picture and description. See [Knulli](README.md#knulli-anbernic-handhelds-experimental).

**The application identifies this release as 0.2.10 on every device.**

## v0.2j

**Your network in the top bar, on phones, tablets and TVs.** Before, the library's top bar showed grey bars and a dash on iPhone, iPad, Android and Google TV. It now shows **Wi-Fi**, **LAN** or the mobile network (**5G**, **4G**…), with the signal's bars.

- **On Android and Google TV**, the bars show the Wi-Fi or mobile signal strength.
- **On iPhone and iPad**, the bars come from iOS's own status bar. Apple gives apps no signal strength, so if your iOS doesn't provide the bars, only the network's name is shown.

Switch and Switch 2 are unchanged. **The application identifies this release as 0.2.9 on every device.**

## v0.2i

**A new keyboard on every device, and World of Warcraft follows your button setting.** On **Switch, Switch 2, iPhone, iPad, Android and Google TV**.

- **The purple keyboard, everywhere.** **ZR + R3** (**RT + R3** on other controllers) now opens NxNow's own keyboard over the game, on every device. It replaces the Switch keyboard. Move with the D-pad or the left stick. **A** types, **B** deletes, **X** adds a space, **Y** switches capitals and **L3** shows the symbols (@#&). **+** (**Menu**) sends Enter and **−** (**View**) closes it. Only the characters your game's keyboard layout can type are shown, so an AZERTY game gets an AZERTY keyboard.
- **Make it yours.** **L / R** (**LB / RB**) change its opacity and **ZL / ZR** (**LT / RT**) its size, right in the game. They are also in **Settings › Advanced options › Virtual keyboard** and are kept for next time.
- **Type with your fingers.** On a touchscreen, and on the Switch in handheld mode, a key types as soon as your finger lands on it. Hold the line of text or the keyboard's edge for **3 seconds** (a purple bar fills), then drag it anywhere: it stays there.
- **World of Warcraft follows your setting.** A/B and X/Y are no longer swapped by force in WoW: **Button mapping** on Switch, and **Swap A/B and X/Y** on phones, tablets and TVs, now decide in every game, WoW included. The right choice depends on your controller.
- **A nicer touch-controller editor.** Hold the controller button at the top of the screen: a purple window sets the size and opacity of each control with sliders and round − / + buttons. It no longer moves when you change the size, a 3-second hold moves it, and it has its own size and opacity (**This window**).

**The application identifies this release as 0.2.8 on every device, Switch and Switch 2 included.**

## v0.2h

**Smoother streaming on every device: Switch, Switch 2, iPhone, iPad, Android and Google TV.** **v0.2g and earlier versions have stream anomalies**: a lost video packet was never recovered, so the picture froze until the next full image, and Google TV and Android decoded the video on the processor, far too slowly for most TVs. Please update every device.

- **Lost packets come back.** The server resends lost video packets on a separate repair stream, which NxNow now reads on every device: a lost packet no longer freezes the picture until the next full image.
- **Fewer lost packets, especially on Wi-Fi.** The server spreads each picture's packets over time, the stream starts at a moderate bitrate and climbs as far as the connection allows, and missing packets are asked for again the way the official apps do.
- **Hardware video decoding on Google TV and Android.** The video chip decodes the stream and shows each picture directly, without copies, instead of the processor. If a chip cannot show the picture, NxNow switches back to the processor by itself. Wi-Fi stays at full speed during a game (no power saving or background scans), and the video chip is no longer reset after a lost picture.
- **Lighter video on iPhone and iPad.** Decoded pictures go straight to the screen instead of being copied through memory.
- **Quit a game with the controller.** On a phone, tablet or TV, hold **View + Menu** (**Select + Start** on other controllers) for **4 seconds** to end the GeForce NOW session.
- **Your microphone on a TV, phone or tablet**: a headset or USB microphone plugged into the device is used for voice chat when the Microphone setting is on.
- **No more Switch names on phones, tablets and TVs**: the setting is now **Swap A/B and X/Y**, and help screens name your controller's buttons. The stats overlay no longer shows a battery level on a TV.

**The application identifies this release as 0.2.7 on every device, Switch and Switch 2 included.**

## v0.2g

**NxNow arrives on Android phones, tablets and Google TV**, and the iPhone and iPad version gets much smoother. **Nothing changes on Switch and Switch 2**: the v0.2g release includes their v0.2f files unchanged.

- **NxNow on Android and Google TV.** One file, **`NxNow-Android.apk`**, for phones, tablets, Google TV and Android TV (Android 7.0 or later), with the same on-screen controller as on iPhone. On a TV, the remote moves through the menus and a Bluetooth controller plays. See [Android and Google TV](README.md#android-and-google-tv).
- **Smoother video on iPhone and iPad.** The device's video chip now decodes the stream.
- **Choose your video codec on iPhone and iPad.** **Settings › Video codec**: **AV1** (default), **H.265** or **H.264**. AV1 needs an iPhone 15 Pro or later, or an iPad with an M3 chip or newer; other devices switch to H.265 by themselves, and H.264 is the last resort.
- **No more frozen picture on sign-in pages**, **clean sound** without clicks, and **a normal volume** (a percentage, 100 % by default) on phones and tablets.
- **Clean picture edges.** The sides of the picture stay black instead of showing stretched pixels.
- **Mouse mode by default** on a phone or tablet without a controller, ready for launcher sign-in.
- **View and Menu are separate buttons** on the on-screen controller: move, resize or hide each one on its own. **A quick tap on View now reaches the game**, for example to open Diablo's map.

**The iPhone, iPad and Android versions identify this release as 0.2.6.** The Switch NROs remain 0.2.5 (v0.2f).

## v0.2f

**New platforms: Nintendo Switch 2, iPhone and iPad, with Android coming next**, plus **microphone support**.

- **NxNow now runs on Nintendo Switch 2.** Download **`NxNow-Switch2.nro`** for a Switch 2. **`NxNow.nro`** remains the version for Switch, Switch OLED and Switch Lite. See [Nintendo Switch 2](README.md#nintendo-switch-2) for installation and differences.
- **NxNow on iPhone and iPad, with a virtual gamepad.** The phone and tablet version adds an on-screen controller: **play GeForce NOW games without a controller, using only your touchscreen**, in addition to the Switch version! A Bluetooth or USB controller works too: the on-screen one steps aside while it is connected. See [iPhone and iPad](README.md#iphone-and-ipad) and [On a touchscreen](README.md#on-a-touchscreen).
- **Android is next.** The Android version, with the same on-screen controller, is coming in a next update.
- **A touch controller you can make your own.** Xbox layout with two sticks, D-pad, A B X Y, bumpers, triggers, View and Menu. Hold the small controller button at the top of the screen to move, resize or hide each control. Size, opacity and the buttons at the top are also in **Settings › Advanced options**.
- **Sign in to launchers by touch.** The **Mouse** and **Touch** buttons at the top of the screen turn your finger into the mouse, for the EA app, Battle.net and other launchers, and **ABC** opens your phone's keyboard to type.
- **Talk in your games with a microphone.** On Switch, connect a headset with a microphone to the console; on a phone or tablet, its own microphone or headset is used. Then set **Settings › Advanced options › Controls & audio › Microphone** to **Enabled**. Your voice is sent to the game from the next launch. See [Microphone](README.md#microphone).
- **The microphone is off by default.** Nothing is captured until you turn it on, and only while a game is streaming. Every version includes it.

All the improvements from v0.2e are included. **The application and hbmenu identify this release as 0.2.5.**

## v0.2e

A small visual update with a **new logo for the application** and a clearer launch screen.

- **New NxNow V3 app icon.** Used in hbmenu, at startup, during loading and as the temporary image placeholder. The GitHub page now uses the same logo.
- **Consistent cloud branding.** The cloud-only **NxNow Externe** logo appears in the app headers, including game details, game launch, sign-in and stream status. **NxNow is written in white** beside the logo in the menu, details, launch and stream-status headers.
- **A more compact menu logo.** Its 54 × 54 size matches the navigation buttons.
- **Long game titles stay in their space.** Launch titles use at most two lines, with a smaller font when needed and an ellipsis for exceptionally long names, keeping the instructions and cancel button clear.
- **New screenshots from a real Switch.** See the updated library, game launch, in-game chat, performance HUD, language selection and settings below.

All the keyboard and streaming improvements from v0.2d are included. **The application and hbmenu identify this release as 0.2.4.**

## v0.2d

This update fixes the problems reported by players after v0.2c. **Thank you all for your valuable feedback and your precious help!**

- **Battle.net sign-in works with the on-screen keyboard.** In Mouse & Keyboard Mode, **ZR + R3** now opens a plain keyboard. It no longer submits the empty email or password form on its own. See the [FAQ](FAQ.md) for the step-by-step sign-in guide.
- **No more "controller disconnected" messages when typing.** Opening or closing the keyboard no longer makes games think the controller was unplugged. This removes Diablo IV's *"Please reconnect your controller"* and World of Warcraft's *Xbox 360 Controller / Input controller #1 connected/disconnected* chat messages.
- **ZR + R3 also closes the keyboard.** Press the same shortcut again to close it. What you have already typed stays in the text field.
- **Sharp pictures for games added from the catalog.** Their library background is now loaded in high definition, and their vertical cover fills the whole card in the library.
- **Catalog and Library buttons** at the top of the screen no longer touch each other.

> **Have fun, everyone!**

## v0.2c

- **Even more stable streaming, especially in demanding games such as Counter-Strike 2.** NxNow now absorbs the large bursts of data that heavy scenes send at once, instead of losing part of them over Wi-Fi.
- **Much better 60 FPS.** Pictures are no longer skipped in pairs when they arrive slightly bunched up, which removes the judder and the apparent FPS drops at 60 FPS.
- **Smarter recovery from lost packets.** When a packet goes missing, NxNow waits just long enough for GeForce NOW to resend it (based on your measured connection delay) instead of freezing the picture. There is no extra delay when nothing is lost.
- **New *Diagnostics* option** in Settings › Controls & audio, to save a detailed stream log when reporting a problem.

> **Recommended settings:** a maximum bitrate of **20 Mbps** gives the best balance of image quality and stability, at 30 or 60 FPS. On Wi-Fi, stay close to your router and prefer 5 GHz.

## v0.2b

- **Most popular games.** The catalog has a new *Most popular games* view, ranked by GeForce NOW's own popularity ranking (sign-in required). Also available from the main menu.
- **Add or remove games from your library.** The page of any game in your library now offers *Remove from my library*, next to *I own this game* in the catalog. Games you added in NxNow are deleted; games from your GeForce NOW account are hidden in NxNow and can be added back from the catalog at any time.
- **Fully working on-screen keyboard.** Every character, including digits, symbols and accents, now arrives exactly as typed in chats and text fields. NxNow automatically follows your console's keyboard layout (AZERTY, QWERTY, QWERTZ…) and sets the cloud PC to match.
- **Smoother audio and video streams.** Improved handling of the audio and video streams: the picture now catches up instantly after a network or decoding hiccup, so fast-paced games such as Counter-Strike 2 stay responsive.
- **Faster catalog browsing.** Game thumbnails you have already seen show up instantly, using a small, strictly limited amount of memory.
- **Purple and white paging buttons** that match the NxNow look.

> If the stream still stutters and the sound crackles, check your Wi-Fi first: get closer to your router and prefer 5 GHz.
