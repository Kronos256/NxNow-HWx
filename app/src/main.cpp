#ifdef __SWITCH__
#include <switch.h>
#include <sys/stat.h>
#endif
#ifdef __SWITCH2__
#include <switch2/services/vi2.h>
#endif

#include <curl/curl.h>

#include <borealis.hpp>
#if defined(NXNOW_SDL2)
// Knulli: a Linux program on the handheld's own SDL2.
#include <SDL2/SDL.h>
#include "input/builtin_pad_labels.hpp"
#include "platform/mobile_platform.hpp"
#elif defined(NXNOW_MOBILE)
// iOS and Android start the app through SDL: main() becomes SDL_main.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "platform/mobile_platform.hpp"
#endif
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <string>
#include <utility>

#include "main_activity.hpp"
#include "input/face_button_swap.hpp"
#include "app_paths.hpp"
#include "StreamView.hpp"
#include "stream/ffmpeg/AVFrameHolder.hpp"
#include "cover_image_cache.hpp"
#include "gfn_client.hpp"
#include "home_shortcut.hpp"
#include "localization.hpp"
#include "power_clocks.hpp"
#include "stream_diagnostics.hpp"
#include "stream_settings.hpp"
#include "ui_theme.hpp"

namespace
{

void EnsureLogDirectory()
{
    nxnow::PrepareAppStorage();
    // QR device authorization never needs an account password. Remove any
    // legacy quick-login vault left by older builds before the UI starts.
    nxnow::GfnClient().ClearAllNativeCredentials();
}

void AppendBootLog(const std::string& line)
{
    EnsureLogDirectory();

    std::ofstream stream(nxnow::AppHomePath() + "/boot.log", std::ios::app);
    if (!stream.is_open())
        return;

    stream << line << '\n';
}

} // namespace

#ifdef __SWITCH__
namespace
{

#ifdef __SWITCH2__
} // namespace

// From Borealis's switch_wrapper.c: the UDP receive buffer the socket driver accepted.
extern "C" u32 brls_switch2_udp_rx_buf_size;

namespace
{

// Switch 2: console mode, window and display sizes, refresh rate and UDP buffer, for
// testers' boot logs.
void AppendSwitch2DisplayLog()
{
    u32 width = 0, height = 0;
    nwindowGetDimensions(nwindowGetDefault(), &width, &height);
    s32 default_width = 0, default_height = 0;
    appletGetDefaultDisplayResolution(&default_width, &default_height);
    u32 hz = 0;
    bool vrr = false;
    Vi2Display* display = nullptr;
    if (R_SUCCEEDED(nwindowGetVi2Display(nwindowGetDefault(), &display)))
        vi2QueryDisplayRefreshRate(display, &hz, &vrr);
    AppendBootLog(std::string("switch2: mode=") +
                  (appletGetOperationMode() == AppletOperationMode_Handheld ? "handheld" : "docked") +
                  " window=" + std::to_string(width) + "x" + std::to_string(height) +
                  " default=" + std::to_string(default_width) + "x" + std::to_string(default_height) +
                  " refresh=" + std::to_string(hz) + "Hz vrr=" + (vrr ? "on" : "off") +
                  " udp_rx=" + std::to_string(brls_switch2_udp_rx_buf_size));
}
#endif

void ShowStartupFailure(const std::string& message)
{
    AppendBootLog("startup failure: " + message);

    consoleInit(nullptr);
    consoleClear();
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);

    PadState pad;
    padInitializeDefault(&pad);

    printf("NxNow failed to start.\n\n");
    printf("%s\n\n", message.c_str());
    printf("A boot log was written to:\n");
    printf("sdmc:/switch/NXNow/boot.log\n\n");
    printf("Press PLUS or B to exit.\n");

    while (appletMainLoop())
    {
        padUpdate(&pad);
        const u64 down = padGetButtonsDown(&pad);
        if (down & (HidNpadButton_Plus | HidNpadButton_B))
            break;

        consoleUpdate(nullptr);
    }

    consoleExit(nullptr);
}

} // namespace
#else
namespace
{

void ShowStartupFailure(const std::string& message)
{
    AppendBootLog("startup failure: " + message);
#if defined(PLATFORM_KNULLI)
    std::fprintf(stderr, "NxNow failed to start: %s\n", message.c_str());
#endif
#if defined(NXNOW_MOBILE)
    const std::string text = "NxNow failed to start.\n\n" + message;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "NxNow", text.c_str(), nullptr);
#endif
}

} // namespace
#endif

int main(int argc, char* argv[])
{
    if (argc > 0 && argv && argv[0])
        nxnow::shortcut::SetExecutablePath(argv[0]);
    auto launch_request = nxnow::shortcut::ReadLaunchRequest(argc, argv);

#if defined(PLATFORM_KNULLI)
    // Borealis's log reaches the port's log.txt line by line, even on a crash.
    setvbuf(stdout, nullptr, _IOLBF, 0);
    // The handheld's printed A confirms, as in Knulli's menu (before SDL
    // reads the mapping).
    if (const char* mapping = std::getenv("SDL_GAMECONTROLLERCONFIG"))
        setenv("SDL_GAMECONTROLLERCONFIG", nxnow::input::BuiltInPadByLabels(mapping).c_str(), 1);
#endif
#if defined(NXNOW_MOBILE)
    std::string data_error;
    if (!nxnow::mobile::EnterDataDirectory(data_error))
    {
#if defined(PLATFORM_KNULLI)
        // No message box on the handheld's framebuffer: the port's log.txt.
        std::fprintf(stderr, "NxNow failed to start: %s\n", data_error.c_str());
#endif
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "NxNow", data_error.c_str(), nullptr);
        return EXIT_FAILURE;
    }
#endif
#if defined(__ANDROID__)
    // Back (the remote's button, the phone's back gesture) is Borealis's B:
    // it goes back a screen instead of sending NxNow to the background.
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif
    nxnow::PrepareAppStorage();
    AppendBootLog("boot: entered main()");
    // A game killed with the clock capped left it that way; put it back.
    nxnow::RestoreLeftoverPowerClocks();

#ifdef __SWITCH__
    appletSetWirelessPriorityMode(AppletWirelessPriorityMode_OptimizedForWlan);
#endif

    // Quiet by default; Diagnostics turns verbose logging back on.
    brls::Logger::setLogLevel(brls::LogLevel::LOG_WARNING);

    try
    {
        AppendBootLog("boot: calling curl_global_init()");

        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
        {
            ShowStartupFailure("curl_global_init failed");
            return EXIT_FAILURE;
        }

        AppendBootLog("boot: curl_global_init ok");
        AppendBootLog("boot: calling brls::Application::init()");
#if defined(PLATFORM_KNULLI)
        // The handheld's whole screen, at its own size (640 x 480 on most).
        VideoContext::FULLSCREEN = true;  // Borealis declares it outside brls::
#endif

        if (!brls::Application::init())
        {
            ShowStartupFailure("brls::Application::init returned false");
            curl_global_cleanup();
            return EXIT_FAILURE;
        }

        AppendBootLog("boot: brls::Application::init ok");
#if defined(NXNOW_MOBILE)
        // Game sound and microphone (Borealis only starts video, events and controllers).
#if defined(NXNOW_SDL2)
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
#else
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
#endif
            AppendBootLog(std::string("boot: SDL audio unavailable: ") + SDL_GetError());
#endif
        brls::Application::getExitEvent()->subscribe([] {
            nxnow::ShutdownCoverImageWorker();
        });
        AppendBootLog("boot: creating window");

        const nxnow::StreamSettings startup_settings = nxnow::LoadStreamSettings();
        nxnow::SetInterfaceLanguage(startup_settings.interface_language);
        // Settings > Diagnostics: when off (the default) the per-frame timing
        // lines (ui_frame, present_swap, drm_timing, slow_present, slow_frame)
        // and the stream trace stay silent, so normal play does no per-frame
        // SD-card writing.
        brls::Logger::setLogLevel(startup_settings.debug_diagnostics
                                      ? brls::LogLevel::LOG_DEBUG
                                      : brls::LogLevel::LOG_WARNING);
#if defined(PLATFORM_KNULLI)
        nxnow::mobile::SetInterfaceSize(startup_settings.interface_size);
#endif
        brls::Application::createWindow("NxNow");
#if defined(NXNOW_MOBILE)
        nxnow::mobile::SetAvoidNotch(startup_settings.avoid_notch);
#endif
        nxnow::ui::InitializeThemeAndFonts();
        // "Swap A/B and X/Y" ("Xbox mapping" on the Switch) also swaps the menus.
        brls::Application::setSwapInputKeys(nxnow::input::SwapsFaceButtons(startup_settings.controller_layout));
        AppendBootLog("boot: window created");
#ifdef __SWITCH2__
        AppendSwitch2DisplayLog();
#endif

        // Plus is an in-game Xbox Start/Guide input. Borealis otherwise binds
        // BUTTON_START globally to Application::quit() before StreamView sees it.
        brls::Application::setGlobalQuit(false);
        brls::Application::setFPSStatus(false);
#if defined(NXNOW_LINUX)
        // Frame-driven presentation: while a stream runs and no new decoded
        // frame is ready, skip drawing/presenting so we present once per
        // arriving frame (like the Luna client) instead of on a fixed tick.
        brls::Application::setFrameGate([] {
            static auto last_draw = std::chrono::steady_clock::now();
            const auto now = std::chrono::steady_clock::now();
            // Do not skip until the stream has presented its first frame, so
            // the "preparing" screen draws and the session can get going.
            if (!StreamViewActive() || !StreamPresentedFirstFrame())
            {
                last_draw = now;
                return false;
            }
            if (AVFrameHolder::instance().getFrameQueueSize() > 0)
            {
                last_draw = now;
                return false;
            }
            // No new frame: keep WebRTC alive, then hold (skip draw + swap) so
            // the panel keeps the last picture instead of showing a repeat.
            StreamPollActive();
            // Bound the hold: if nothing has been drawn for a while (a stalled
            // or ended stream), draw anyway so end-of-stream detection, the
            // auto-exit and input forwarding keep running instead of freezing
            // on the last frame. Steady play is unaffected: a picture arrives
            // within an interval, so this branch is not reached. The bound is
            // generous (500 ms) so a brief server burst is not mistaken for a
            // stall; whether the stream has ended is decided by DetectStreamEnd,
            // not by this timer.
            if (now - last_draw >= std::chrono::milliseconds(500))
            {
                last_draw = now;
                return false;
            }
            return true;
        });
        // L1 + Select + Start quits locally. Under NxNow-KMS the kiosk (and its
        // exit hotkey) is stopped, so the app must handle its own quit; this
        // also works in the normal Wayland mode.
        brls::Application::getRunLoopEvent()->subscribe([] {
            static brls::ControllerState combo {};
            brls::Application::getPlatform()->getInputManager()
                ->updateUnifiedControllerState(&combo);
            if (combo.buttons[brls::BUTTON_LB] && combo.buttons[brls::BUTTON_BACK] &&
                combo.buttons[brls::BUTTON_START])
                brls::Application::quit();
        });
#endif
        nxnow::SetStreamDiagnosticsEnabled(
            startup_settings.debug_diagnostics);

        AppendBootLog("boot: pushing main activity");
        brls::Application::pushActivity(
            new nxnow::MainActivity(std::move(launch_request)));
        AppendBootLog("boot: main activity pushed");

        while (brls::Application::mainLoop())
            ;

        nxnow::ShutdownCoverImageWorker();
        AppendBootLog("boot: main loop exited");
        curl_global_cleanup();
        return EXIT_SUCCESS;
    }
    catch (const std::exception& ex)
    {
        ShowStartupFailure(std::string("Unhandled exception: ") + ex.what());
    }
    catch (...)
    {
        ShowStartupFailure("Unhandled non-standard exception");
    }

    nxnow::ShutdownCoverImageWorker();
    curl_global_cleanup();
    return EXIT_FAILURE;
}
