#include "settings_tab.hpp"
#include "app_state.hpp"
#include "localization.hpp"
#include "membership_tier_policy.hpp"
#include "controls_help_view.hpp"
#include "ui_helpers.hpp"
#include "power_clocks.hpp"
#include "input/combo_button_names.hpp"
#if defined(NXNOW_MOBILE)
#include "platform/mobile_platform.hpp"
#endif

namespace nxnow
{
void SettingsTab::BuildAccountPage()
{
    const auto& state = AppState::Instance();
    auto* account = MakeSection({});
    if (state.HasSession())
    {
        const auto& user = state.session()->user;
        AddInfoLine(account, "User", user.display_name);
        AddInfoLine(account, "Membership", user.membership_tier_verified ? Tr(user.membership_tier) : Tr("Unknown"));
        account->addView(MakeActionRow("Sign out", "Disconnect this account from this console.",
            state.session()->user.display_name,
            [this](brls::View* view) { return ClearSavedLogin(view); }, true));
    }
    else
        account->addView(MakeActionRow("Sign in to GeForce NOW", "Sign in securely using your phone.", "Connect",
            [this](brls::View* view) { return BeginLogin(view); }));
    content_container_->addView(account);
}

void SettingsTab::BuildStreamPage()
{
    auto* stream = MakeSection({});
    stream->addView(MakeOptionRow("Streaming profile",
        "A preset sets resolution, FPS and bitrate together. Custom lets you adjust each value.",
        [this] { return draft_settings_.label; },
        [this](brls::View* view) { return ChooseQualityPreset(view); }));
    if (draft_settings_.preset_id == "custom")
    {
        stream->addView(MakeOptionRow("Resolution", "Applied when a new stream starts.",
            [this] { return std::to_string(draft_settings_.width) + " x " + std::to_string(draft_settings_.height); },
            [this](brls::View* view) { return CycleResolution(view); }));
        stream->addView(MakeOptionRow("Frame rate", "Maximum stream frame rate. Applied to the next game launch.",
            [this] { return std::to_string(draft_settings_.fps) + " FPS"; },
            [this](brls::View* view) { return CycleFrameRate(view); }));
        stream->addView(MakeOptionRow("Maximum bitrate", "Maximum network bitrate, not a constant target. Applied to the next game launch.",
            [this] { return BitrateValue(draft_settings_.bitrate_kbps); },
            [this](brls::View* view) { return CycleBitrate(view); }));
    }
#if defined(NXNOW_MOBILE)
    // Phones, tablets and handhelds: their screens rarely have the game's shape.
    stream->addView(MakeOptionRow("Picture format",
        "The whole picture keeps its shape, with black bars where the screen's shape differs from the game's. Stretched fills the screen by stretching it; zoomed fills it by cutting the edges. Applied to the next game launch.",
        [this] { return PictureFitLabel(draft_settings_.picture_fit); },
        [this](brls::View* view) { return ChoosePictureFit(view); }));
#endif
#if defined(PLATFORM_IOS)
    stream->addView(MakeOptionRow("Video codec",
        "AV1 gives the best picture for the same bitrate but needs an iPhone 15 Pro, an iPad or Mac with an M3 chip, or newer: other devices use H.265. H.264 is the last resort. The video chip decodes all three. Applied to the next game launch.",
        [this] {
            const auto wanted = video::ParseVideoCodec(draft_settings_.codec);
            const auto used = video::ResolveVideoCodec(wanted, mobile::DecodesInHardware);
            std::string label = video::VideoCodecLabel(wanted);
            if (used != wanted)
                label += std::string(" → ") + video::VideoCodecLabel(used);
            return label;
        },
        [this](brls::View*) {
            draft_settings_.codec = video::VideoCodecName(
                video::NextVideoCodec(video::ParseVideoCodec(draft_settings_.codec)));
            MarkDirty();
            return true;
        }));
#endif
#if defined(NXNOW_LINUX)
    stream->addView(MakeOptionRow("Hardware decoding",
        "Decodes H.264 on the RK3566's Hantro video processor instead of the CPU. Turn off to compare with software decoding.",
        [this] { return draft_settings_.video_backend == "Software" ? "Disabled" : "Enabled"; },
        [this](brls::View* view) { return ToggleHardwareDecoding(view); }));
    stream->addView(MakeOptionRow("Zero-copy",
        "Draws the decoder's buffer on the GPU without copying it through memory. Turn off if the picture is wrong.",
        [this] { return draft_settings_.zero_copy ? "Enabled" : "Disabled"; },
        [this](brls::View* view) { return ToggleOption(&StreamSettings::zero_copy); }));
    stream->addView(MakeOptionRow("Frame pacing",
        "How the video queue trades latency for smoothness. Off is balanced; Balanced and Smooth hold an extra frame longer before dropping it (fewer skips, more latency); Lowest latency always shows the freshest frame (the Luna client's model); Lazy mailbox drops a picture only when it is stale, for fewer skips at low latency.",
        [this] {
            return draft_settings_.frame_pacing == 4 ? "Lazy mailbox"
                 : draft_settings_.frame_pacing == 3 ? "Lowest latency"
                 : draft_settings_.frame_pacing == 2 ? "Smooth"
                 : draft_settings_.frame_pacing == 1 ? "Balanced" : "Off";
        },
        [this](brls::View* view) { return CycleFramePacing(view); }));
    if (const auto cpu_clocks = AvailableCpuMhz(); !cpu_clocks.empty())
        stream->addView(MakeOptionRow("Maximum CPU frequency",
            "Caps the CPU clock while a game runs, to save power and heat. The system's own value comes back when the game ends, the app closes, or after a crash. System leaves it alone.",
            [this] {
                return draft_settings_.cpu_max_mhz > 0
                    ? std::to_string(draft_settings_.cpu_max_mhz) + " MHz" : std::string("System");
            },
            [this, cpu_clocks](brls::View*) {
                return ChooseClockMhz("Maximum CPU frequency", cpu_clocks, &StreamSettings::cpu_max_mhz);
            }));
    if (const auto gpu_clocks = AvailableGpuMhz(); !gpu_clocks.empty())
        stream->addView(MakeOptionRow("Maximum GPU frequency",
            "Caps the GPU clock while a game runs, to save power and heat. The system's own value comes back when the game ends, the app closes, or after a crash. System leaves it alone.",
            [this] {
                return draft_settings_.gpu_max_mhz > 0
                    ? std::to_string(draft_settings_.gpu_max_mhz) + " MHz" : std::string("System");
            },
            [this, gpu_clocks](brls::View*) {
                return ChooseClockMhz("Maximum GPU frequency", gpu_clocks, &StreamSettings::gpu_max_mhz);
            }));
#endif
    content_container_->addView(stream);
}

void SettingsTab::BuildPreferencesPage()
{
    auto* controls = MakeSection("Controls & audio");
#if defined(NXNOW_MOBILE)
    // "Switch" keeps each letter on its button; "Xbox" swaps A/B and X/Y.
    controls->addView(MakeOptionRow("Swap A/B and X/Y",
        "Swaps the A and B buttons, and X and Y, of a controller in hand, in NxNow's menus and in games. The touch controller keeps its letters.",
        [this] { return draft_settings_.controller_layout == "Xbox" ? "Enabled" : "Disabled"; },
        [this](brls::View* view) { return ToggleControllerLayout(view); }));
#else
    controls->addView(MakeOptionRow("Button mapping",
        "Current mapping uses Xbox positions (A/B and X/Y swapped, in NxNow's menus too). Switch mapping matches the letters: A=A, B=B, X=X, Y=Y. L=LB, R=RB, ZL=LT, ZR=RT in both modes.",
        [this] { return draft_settings_.controller_layout == "Switch" ? "Switch mapping" : "Xbox mapping"; },
        [this](brls::View* view) { return ToggleControllerLayout(view); }));
#endif
    controls->addView(MakeOptionRow("D-pad as left stick",
        "For a controller without sticks: in a game, the D-pad moves the left stick. The menus and the purple keyboard keep the D-pad. Applied to the next game launch.",
        [this] { return draft_settings_.dpad_left_stick ? "Enabled" : "Disabled"; },
        [this](brls::View*) { return ToggleOption(&StreamSettings::dpad_left_stick); }));
    {
        // Named as the controller in hand prints them (Select, View, Share...).
        const auto names = input::ControllerComboButtonNames();
        controls->addView(MakeOptionRow(
            TrFormat("{0} + {1} / {2}: L3 / R3", {names.select, names.left_bumper, names.right_bumper}),
            TrFormat("For a controller or handheld without sticks: in a game, hold {0} and press {1} or {2} to click the left or right stick (L3 or R3). {0} alone still reaches the game. Applied to the next game launch.",
                     {names.select, names.left_bumper, names.right_bumper}),
            [this] { return draft_settings_.select_stick_clicks ? "Enabled" : "Disabled"; },
            [this](brls::View*) { return ToggleOption(&StreamSettings::select_stick_clicks); }));
        controls->addView(MakeOptionRow(
            TrFormat("{0} + D-pad: D-pad", {names.select}),
            TrFormat("While the D-pad is the left stick: in a game, hold {0} and press the D-pad to send the real D-pad. {0} alone still reaches the game. Applied to the next game launch.",
                     {names.select}),
            [this] { return draft_settings_.select_dpad ? "Enabled" : "Disabled"; },
            [this](brls::View*) { return ToggleOption(&StreamSettings::select_dpad); }));
        controls->addView(MakeOptionRow(
            TrFormat("{0} + A/B/X/Y: right stick", {names.select}),
            TrFormat("For a controller or handheld without a right stick: in a game, hold {0} and press the top, bottom, left or right button among A, B, X and Y to push the right stick that way. Two buttons side by side make a diagonal. {0} alone still reaches the game. Applied to the next game launch.",
                     {names.select}),
            [this] { return draft_settings_.select_face_stick ? "Enabled" : "Disabled"; },
            [this](brls::View*) { return ToggleOption(&StreamSettings::select_face_stick); }));
    }
    controls->addView(MakeOptionRow("Mouse speed",
        "Adjust left-stick mouse speed. L3 + R3 switches between mouse and gamepad in every game.",
        [this] { return std::to_string(draft_settings_.mouse_speed_percent) + " %"; },
        [this](brls::View* view) { return ChooseMouseSpeed(view); }));
    controls->addView(MakeOptionRow("Audio output", "Enable or mute GeForce NOW audio.",
        [this] { return draft_settings_.audio_enabled ? "Enabled" : "Muted"; },
        [this](brls::View* view) { return ToggleAudio(view); }));
    controls->addView(MakeOptionRow("Volume", "Adjust stream audio volume.",
#if defined(NXNOW_MOBILE)
        [this] { return std::to_string(draft_settings_.audio_volume) + " %"; },
#else
        [this] { return std::to_string(draft_settings_.audio_volume / 100) + "x"; },
#endif
        [this](brls::View* view) { return CycleAudioVolume(view); }));
    controls->addView(MakeOptionRow("Microphone",
#if defined(NXNOW_MOBILE)
        "Send your voice to the game with the microphone of your phone or tablet, or a headset or microphone plugged in (USB or Bluetooth), on a TV too. Plugged in during a game, it is picked up within a few seconds. Applied to the next game launch.",
#else
        "Send your voice to the game with a USB headset or a headset plugged into the console. Applied to the next game launch.",
#endif
        [this] { return draft_settings_.microphone_enabled ? "Enabled" : "Disabled"; },
        [this](brls::View* view) { return ToggleMicrophone(view); }));
    controls->addView(MakeOptionRow("Stream stats overlay",
#if defined(NXNOW_MOBILE)
        "Show FPS, bitrate, latency and battery level. Press LB + RB + View during play to toggle these stats.",
#else
        "Show FPS, bitrate, latency and battery level. Press L + R + Minus during play to toggle these stats.",
#endif
        [this] { return draft_settings_.stats_overlay_enabled ? "Enabled" : "Disabled"; },
        [this](brls::View* view) { return ToggleStatsOverlay(view); }));
    controls->addView(MakeOptionRow("Diagnostics",
        "Writes detailed stream logs to sdmc:/switch/NXNow/stream_trace.log to investigate lag, freezes or packet loss. Leave disabled for normal play.",
        [this] { return draft_settings_.debug_diagnostics ? "Enabled" : "Disabled"; },
        [this](brls::View* view) { return ToggleDiagnostics(view); }));
    content_container_->addView(controls);
#if defined(NXNOW_MOBILE)
    BuildTouchSections();
#else
    // The purple keyboard (+ and - in a game).
    auto* keyboard = MakeSection("Virtual keyboard");
    keyboard->addView(MakeOptionRow("Keyboard size",
        "The size of the purple keyboard over the game. Smaller, more of the game shows above it.",
        [this] { return std::to_string(draft_settings_.virtual_keyboard_size) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Keyboard size", {40, 50, 60, 70, 80, 90, 100},
                                 &StreamSettings::virtual_keyboard_size);
        }));
    keyboard->addView(MakeOptionRow("Keyboard opacity",
        "How much of the game shows through the purple keyboard. The keys' letters stay readable.",
        [this] { return std::to_string(draft_settings_.virtual_keyboard_opacity) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Keyboard opacity", {20, 30, 40, 50, 60, 70, 80, 90, 100},
                                 &StreamSettings::virtual_keyboard_opacity);
        }));
    content_container_->addView(keyboard);
#endif
}

#if defined(NXNOW_MOBILE)
void SettingsTab::BuildTouchSections()
{
    // A TV has neither a notch nor a touchscreen; its keyboard stays (Menu + View).
    const bool television = mobile::IsTelevision();
    if (!television) {
    auto* screen = MakeSection("Screen");
    screen->addView(MakeOptionRow("Screen notch",
        "Avoid it: the interface and the game stay clear of the notch and the rounded corners, in a slightly smaller picture. Full screen: the whole screen, the notch may hide the sides.",
        [this] { return draft_settings_.avoid_notch ? "Avoid it" : "Full screen"; },
        [this](brls::View*) { return ToggleOption(&StreamSettings::avoid_notch); }));
    content_container_->addView(screen);

    // The same choices as LunaONE's touch controller and virtual keyboard.
    auto* touch = MakeSection("Touch controller");
    touch->addView(MakeOptionRow("Touch controller",
        "Shows a controller on screen during a game, to play with the touchscreen alone. It hides while a controller is connected. In a game, hold its button at the top of the screen to move, resize or hide the controls.",
        [this] { return draft_settings_.touch_controls ? "Enabled" : "Disabled"; },
        [this](brls::View*) { return ToggleOption(&StreamSettings::touch_controls); }));
    touch->addView(MakeOptionRow("Touch controller opacity", "How visible the controls are over the game.",
        [this] { return std::to_string(draft_settings_.touch_opacity) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Touch controller opacity", {5, 10, 20, 40, 60, 80, 100}, &StreamSettings::touch_opacity);
        }));
    touch->addView(MakeOptionRow("Touch controller size",
        "The size of the whole controller. Each control can also be resized in the game.",
        [this] { return std::to_string(draft_settings_.touch_size) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Touch controller size", {20, 30, 40, 50, 60, 70, 80, 90, 100, 120, 140},
                                 &StreamSettings::touch_size);
        }));
    touch->addView(MakeOptionRow("Touch controller layout",
        "Custom: the places, sizes and hidden controls chosen in a game. Default brings back the usual layout.",
        [this] { return draft_settings_.touch_layout.empty() ? "Default" : "Customized"; },
        [this](brls::View* view) { return ChooseTouchLayout(view); }));
    touch->addView(MakeOptionRow("Controller button opacity",
        "The button at the top of the screen that shows or hides the touch controller. At 0 % it is out of sight but still answers a finger.",
        [this] { return std::to_string(draft_settings_.touch_toggle_opacity) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Controller button opacity", {0, 5, 10, 20, 40, 60, 80, 100},
                                 &StreamSettings::touch_toggle_opacity);
        }));
    content_container_->addView(touch);
    }

    auto* keyboard = MakeSection("Virtual keyboard");
#if !defined(PLATFORM_KNULLI)
    // A Knulli handheld has no other keyboard: the purple one stays on.
    keyboard->addView(MakeOptionRow("Virtual keyboard",
        "The purple keyboard, to type in games with a controller or your fingers. The ABC button of the touch controller opens it, and so does Menu + View. Hold its line of text or its edge for 3 seconds to move it.",
        [this] { return draft_settings_.virtual_keyboard ? "Enabled" : "Disabled"; },
        [this](brls::View*) { return ToggleOption(&StreamSettings::virtual_keyboard); }));
#endif
    keyboard->addView(MakeOptionRow("Keyboard button",
        "The ABC button beside the controller button. Hidden, Menu + View still opens the keyboard.",
        [this] { return draft_settings_.keyboard_button ? "Shown" : "Hidden"; },
        [this](brls::View*) { return ToggleOption(&StreamSettings::keyboard_button); }));
    keyboard->addView(MakeOptionRow("Keyboard size",
        "The size of the purple keyboard over the game. Smaller, more of the game shows above it.",
        [this] { return std::to_string(draft_settings_.virtual_keyboard_size) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Keyboard size", {40, 50, 60, 70, 80, 90, 100},
                                 &StreamSettings::virtual_keyboard_size);
        }));
    keyboard->addView(MakeOptionRow("Keyboard opacity",
        "How much of the game shows through the purple keyboard. The keys' letters stay readable.",
        [this] { return std::to_string(draft_settings_.virtual_keyboard_opacity) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Keyboard opacity", {20, 30, 40, 50, 60, 70, 80, 90, 100},
                                 &StreamSettings::virtual_keyboard_opacity);
        }));
    content_container_->addView(keyboard);
}
#endif

void SettingsTab::BuildAppPage()
{
    auto* language = MakeSection({});
    language->addView(MakeOptionRow("App language", "Choose the launcher language.",
        [this] { return InterfaceLanguageLabel(draft_settings_.interface_language); },
        [this](brls::View* view) { return ChooseInterfaceLanguage(view); }));
#if defined(PLATFORM_KNULLI)
    language->addView(MakeOptionRow("Interface size",
        "Makes the text and the whole interface bigger on the handheld's small screen.",
        [this] { return std::to_string(draft_settings_.interface_size) + " %"; },
        [this](brls::View*) {
            return ChoosePercent("Interface size", {100, 115, 130, 150}, &StreamSettings::interface_size);
        }));
#endif
    content_container_->addView(language);
    auto* about = MakeSection({});
    about->addView(MakeActionRow("Controls & help", "Controller shortcuts and automatic USB keyboard/mouse support in every game.", "Open",
        [](brls::View*) {
            brls::Application::pushActivity(new brls::Activity(new ControlsHelpView()));
            return true;
        }));
    about->addView(MakeActionRow("Check for updates", "Check the latest NxNow release on GitHub.", "GitHub",
        [this](brls::View* view) { return CheckForUpdates(view); }));
#if defined(PLATFORM_KNULLI)
    // A port has no system button that closes it: back to Knulli's menu.
    about->addView(MakeActionRow("Quit NxNow", "Close NxNow and return to Knulli.", "Quit",
        [](brls::View*) {
            brls::Application::quit();
            return true;
        }));
#endif
    content_container_->addView(about);
}

void SettingsTab::BuildAdvancedPage()
{
    auto* language = MakeSection("Game preferences");
    language->addView(MakeOptionRow("Game language", "Same as NxNow follows the app language. An explicit language/country overrides it for supported games.",
        [this] { return GameLanguageLabel(draft_settings_.game_language); },
        [this](brls::View* view) { return ChooseGameLanguage(view); }));
    language->addView(MakeOptionRow("Remember game graphics",
        "Ask GeForce NOW to keep supported in-game settings between sessions.",
        [this] { return draft_settings_.persist_game_settings ? "Enabled" : "Disabled"; },
        [this](brls::View* view) { return TogglePersistGameSettings(view); }));
    content_container_->addView(language);
    language->addView(MakeOptionRow("Server location",
        "Choose an advertised GeForce NOW server region. This does not change the game's language or your account country.",
        [this] { return ServerLocationValue(); },
        [this](brls::View* view) { return ChooseServerLocation(view); }));
}
}
