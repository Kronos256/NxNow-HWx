#include "controls_help_view.hpp"
#include "localization.hpp"
#include "ui_theme.hpp"

namespace nxnow
{
ControlsHelpView::ControlsHelpView() : brls::Box(brls::Axis::COLUMN)
{
    setId("controls-help");
    setBackgroundColor(ui::Ground());
    setPadding(28, 64, 24, 64);
    auto* title = ui::MakeLabel(Tr("Controls & help"), 30, ui::Text(), ui::FontRole::Heading);
    title->setMarginBottom(20);
    title->setShrink(0);
    addView(title);

    auto* scroll = new brls::ScrollingFrame();
    scroll->setId("controls-help/scroll");
    scroll->setGrow(1);
    scroll->setMinHeight(0);
    auto* content = new brls::Box(brls::Axis::COLUMN);
    content->setPadding(4, 24, 16, 4);
    const auto paragraph = [content](const char* command, const char* explanation) {
        auto* row = new brls::Box(brls::Axis::COLUMN);
        row->setFocusable(true);
        row->setShrink(0);
        row->setPadding(10, 16, 10, 16);
        row->setMarginBottom(16);
        row->setCornerRadius(10);
        row->setBackgroundColor(ui::Raised());
        auto* keys = ui::MakeLabel(Tr(command), 21, ui::Accent(), ui::FontRole::Heading);
        keys->setSingleLine(false);
        keys->setMarginBottom(8);
        row->addView(keys);
        auto* detail = ui::MakeLabel(Tr(explanation), 19, ui::Text());
        detail->setSingleLine(false);
        row->addView(detail);
        content->addView(row);
    };
#if defined(NXNOW_MOBILE)
    paragraph("Library: Menu", "Menu opens the main menu. Left/right select a cover within this page of ten games. Previous/Next or LB/RB change page. Down reaches Play. Up reaches the toolbar. Search finds titles across your library.");
    paragraph("Keyboard: Menu + View", "Press Menu and View together, then let go, to open the keyboard in any game or loading screen, and again to close it. The D-pad or the left stick moves; A types, B deletes, X adds a space, Y switches capitals, L3 shows the symbols, Menu alone sends Enter and View alone closes. LB and RB alone change its opacity, LT and RT alone its size. On a touchscreen, tap the keys, or ABC to open and close it; hold its line of text or its edge for 3 seconds to move it anywhere.");
    paragraph("WoW chat: Menu + View", "In World of Warcraft, the same buttons open the chat with the keyboard. Menu sends your message; View cancels.");
    paragraph("Quit: hold Menu + View", "Hold both buttons for 5 seconds to stop the session and return to NxNow.");
    paragraph("Stats: LB + RB + View", "Hold LB and RB, then press View to show or hide FPS, bitrate, latency and battery level.");
    paragraph("World of Warcraft: A/B and X/Y", "Swap A/B and X/Y, in Settings, applies to every game, World of Warcraft included.");
    paragraph("Mouse: L3 + R3", "L3 + R3 toggles mouse/gamepad in every game. Left stick moves the pointer; RT left-clicks, LT right-clicks. D-pad sends keyboard arrows; View sends Escape. Adjust pointer speed in Settings.");
    paragraph("Skip intro: hold Menu for 1 second", "Send Escape to skip an intro. Confirm inside the game if requested.");
    paragraph("Keyboard and mouse", "Connect a USB or Bluetooth keyboard and mouse. They work in every game, regardless of its store.");
#else
    paragraph("Library: +", "Plus opens the main menu. Left/right select a cover within this page of ten games. Previous/Next or L/R change page. Down reaches Play. Up reaches the toolbar. Search finds titles across your library.");
    paragraph("Keyboard: + and -", "Press + and - together, then let go, to open the keyboard in any game or loading screen, and again to close it. The D-pad or the left stick moves; A types, B deletes, X adds a space, Y switches capitals, L3 shows the symbols, + alone sends Enter and - alone closes. L and R alone change its opacity, ZL and ZR alone its size. In handheld mode, tap the keys; hold its line of text or its edge for 3 seconds to move it anywhere.");
    paragraph("WoW chat: + and -", "In World of Warcraft, the same buttons open the chat with the keyboard. Plus sends your message; Minus cancels.");
    paragraph("Home: hold + and -", "Hold both buttons for 5 seconds to stop the session and return to NxNow.");
    paragraph("Stats: L + R + -", "Hold L and R, then press - to show or hide FPS, bitrate, latency and battery level.");
    paragraph("World of Warcraft: A/B and X/Y", "Swap A/B and X/Y, in Settings, applies to every game, World of Warcraft included.");
    paragraph("Mouse: L3 + R3", "L3 + R3 toggles mouse/gamepad in every game. Left stick moves the pointer; ZR left-clicks, ZL right-clicks. D-pad sends keyboard arrows; Minus sends Escape. Adjust pointer speed in Settings.");
    paragraph("Skip intro: hold + for 1 second", "Send Escape to skip an intro. Confirm inside the game if requested.");
    paragraph("USB keyboard and mouse", "Connect compatible USB devices to the Switch dock or USB adapter. Keyboard and mouse input is available in every game, regardless of its store.");
#endif
    scroll->setContentView(content);
    scroll->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
    addView(scroll);
    auto* close = new ui::ActionRow(Tr("Press B to close this window"), {}, [](brls::View*) {
        brls::Application::popActivity(); return true;
    });
    close->setId("controls-help/close");
    close->setHeight(48);
    close->setMarginTop(16);
    close->setShrink(0);
    addView(close);
    registerAction(Tr("Close help"), brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity(); return true;
    }, true);
    setLastFocusedView(scroll);
}
}
