#pragma once

#include <string>
#include <vector>

namespace nxnow
{

struct StreamSettings
{
#if defined(PLATFORM_KNULLI)
    // A Knulli handheld decodes in software on its four small cores: the
    // "Handheld" preset (540p, 30 FPS) by default.
    std::string preset_id = "handheld";
    std::string label     = "Handheld";
    int width             = 960;
    int height            = 540;
    int fps               = 30;
    int bitrate_kbps      = 5000;
#else
    std::string preset_id = "balanced";
    std::string label     = "Balanced";
    int width             = 1280;
    int height            = 720;
    int fps               = 60;
    int bitrate_kbps      = 12000;
#endif
#if defined(PLATFORM_IOS)
    // AV1, H265 or H264: the device falls back to the next one it decodes
    // with its video chip (see video_codec_choice.hpp).
    std::string codec     = "AV1";
#else
    std::string codec     = "H264";
#endif
    std::string region    = "Auto";
    bool audio_enabled    = true;
#if defined(NXNOW_MOBILE)
    // Percent of the decoded level: phones decode Opus at full scale.
    int audio_volume      = 100;
#else
    int audio_volume      = 1200;
#endif
    int audio_buffer_ms   = 60;
    // Off by default: the voice is sent only when the player turns it on.
    bool microphone_enabled = false;
    std::string video_backend = "Auto";
    // RK3566: draw the decoder's dma-buf on the GPU without copying it.
    bool zero_copy = true;
    // RK3566: cap the CPU and GPU clock while a game runs (MHz; 0 = no cap).
    int cpu_max_mhz = 0;
    int gpu_max_mhz = 0;
    // Frame pacing: 0 = Off, 1 = Balanced, 2 = Smooth, 3 = Lowest latency,
    // 4 = Lazy mailbox (drop only stale pictures). Default: Lowest latency.
    int frame_pacing = 3;
    bool debug_diagnostics = false;
    bool stats_overlay_enabled = false;
    std::string game_language = "Auto";
    bool persist_game_settings = true;
#if defined(NXNOW_LINUX)
    std::string controller_layout = "Xbox";
#else
    std::string controller_layout = "Switch";
#endif
    // For a controller without sticks: the game gets the D-pad as its left
    // stick (input/dpad_left_stick.hpp).
    bool dpad_left_stick = false;
    // Select + L1 / R1 give the game L3 / R3, and Select + D-pad the D-pad
    // while it is the left stick (input/select_combos.hpp).
    bool select_stick_clicks = false;
    bool select_dpad = false;
    // Select + A / B / X / Y push the right stick toward the button's place.
    bool select_face_stick = false;
    // How the picture fills the screen: "fit" (whole picture, black bars
    // where the shapes differ), "stretch" or "zoom" (video_picture_fit.hpp).
    std::string picture_fit = "fit";
    std::string stream_mode = "Optimal";
    std::string image_quality_mode = "Adaptive";
    std::string interface_language = "auto";
    bool community_proxy_enabled = false;
    std::string community_proxy_url;
    int queue_notify_threshold = 10;
    int mouse_speed_percent = 100;
    // Runtime launch snapshot, always derived from console keyboard settings.
    std::string keyboard_layout = "auto";
    // iPhone, iPad and Android: the on-screen controller, as its editor
    // leaves it (size and opacities in percent, places of its parts). Off,
    // nothing of it shows. The virtual keyboard is LunaONE's purple one
    // (size and opacity in percent); its « ABC » button sits beside the
    // controller's show/hide button.
    bool touch_controls = true;
    bool virtual_keyboard = true;
    bool keyboard_button = true;
    // Phones with a notch: the interface and the game stay inside the safe
    // area (a slightly smaller picture). Off: the whole screen.
    bool avoid_notch = true;
    int touch_size = 100;
    int touch_opacity = 60;
    int touch_toggle_opacity = 60;
    int keyboard_button_opacity = 60;
    int virtual_keyboard_size = 100;
    int virtual_keyboard_opacity = 100;
    // Where a long press put the purple keyboard, in % of the room around it:
    // 0 left to 100 right, 0 top to 100 bottom.
    int virtual_keyboard_x = 50;
    int virtual_keyboard_y = 100;
    // The whole interface, text included, in % of its size (Knulli's small
    // screens: Settings › Interface size).
    int interface_size = 100;
    std::string touch_layout;

    bool operator==(const StreamSettings&) const = default;
};

struct GameLanguageOption
{
    std::string code;
    std::string label;
};

const std::vector<StreamSettings>& StreamPresets();
const std::vector<GameLanguageOption>& GameLanguageOptions();
std::string GameLanguageLabel(const std::string& code);
StreamSettings LoadStreamSettings();
bool SaveStreamSettings(const StreamSettings& settings);
StreamSettings NextStreamPreset(const StreamSettings& current);
std::string FormatStreamSettings(const StreamSettings& settings);

} // namespace nxnow
