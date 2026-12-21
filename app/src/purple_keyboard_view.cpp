// SPDX-License-Identifier: GPL-3.0-only
// The purple keyboard over the menus. Borealis's own input stays blocked
// while it is open: the keyboard takes the buttons Borealis read each frame
// and the touchscreen, and gives them back once every button and finger has
// been let go.

#include "purple_keyboard_view.hpp"

#include "input/face_button_swap.hpp"
#include "input/game_keyboard.hpp"
#include "localization.hpp"
#include "nanovg_canvas.hpp"
#include "stream_settings.hpp"
#include "ui_theme.hpp"
#include "wow_chat_chord.hpp"

#if defined(NXNOW_MOBILE)
#include "platform/mobile_platform.hpp"
#endif

#include <borealis.hpp>

#include <algorithm>
#include <array>
#include <iterator>
#include <chrono>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

namespace nxnow::ui
{
namespace
{
using Clock = std::chrono::steady_clock;
using keyboard::KeyboardAction;

// The letters of the interface's language.
std::string LettersFor(const std::string& language)
{
    if (language == "fr" || language == "es" || language == "it" || language == "ru")
        return language;
    if (language == "uk")
        return "ru";
    return "en";
}

// The last UTF-8 character of a text, removed.
void DropLastCharacter(std::string& text)
{
    std::size_t cut = text.size();
    while (cut > 0 && (static_cast<unsigned char>(text[cut - 1]) & 0xC0) == 0x80)
        --cut;
    if (cut > 0)
        --cut;
    text.resize(cut);
}

constexpr std::size_t kMaxSearchBytes = 64;

class PurpleKeyboardView final : public brls::Box
{
  public:
    PurpleKeyboardView(std::string title, std::string text, std::function<void(const std::string&)> changed,
                       std::function<void(const std::string&)> done)
        : title_(std::move(title)), text_(std::move(text)), changed_(std::move(changed)), done_(std::move(done))
    {
        setWidthPercentage(100);
        setHeightPercentage(100);
        setFocusable(true);
        setHideHighlight(true);
        setHideHighlightBackground(true);
        setHideHighlightBorder(true);
        const auto settings = LoadStreamSettings();
        scale_ = static_cast<float>(settings.virtual_keyboard_size) / 100.0f;
        opacity_ = static_cast<float>(settings.virtual_keyboard_opacity) / 100.0f;
        keyboard_.SetPlace({static_cast<float>(settings.virtual_keyboard_x) / 100.0f,
                            static_cast<float>(settings.virtual_keyboard_y) / 100.0f});
        keyboard::KeyLabels labels;
        labels.space = Tr("Space");
        labels.submit = Tr("Search");
        // The button that opened it waits to be let go (GameKeyboard::Show).
        keyboard_.Show(LettersFor(GetInterfaceLanguage()), std::move(labels));
        brls::Application::blockInputs(true);
    }

    ~PurpleKeyboardView() override
    {
        *alive_ = false;
        if (blocked_)
            brls::Application::unblockInputs();
    }

    bool isTranslucent() override { return true; }
    brls::View* getDefaultFocus() override { return this; }

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style, brls::FrameContext*) override
    {
        area_ = {x, y, width, height};
        const auto now = Clock::now();
        // The buttons Borealis read this frame: polling again would miss a
        // TV remote's short press, which Borealis's own read consumes.
        const brls::ControllerState& state = brls::Application::getControllerState();
        std::vector<brls::RawTouchState> touches;
        brls::Application::getPlatform()->getInputManager()->updateTouchStates(&touches);
        if (closing_)
        {
            WaitForRelease(state, touches);
        }
        else
        {
            ReadController(state, now);
            if (!closing_)
                ReadTouches(touches, now);
            if (!closing_)
                keyboard_.Hold(now);
        }
        if (!closing_)
            Paint(vg, now);
    }

  private:
    keyboard::KeyboardArea Area() const
    {
#if defined(NXNOW_MOBILE)
        const float max_unit = 76.0f * mobile::ReadScreenInsets().units_per_point;
#else
        const float max_unit = 64.0f;
#endif
        return {area_[2], area_[3], max_unit, scale_};
    }

    void ReadController(const brls::ControllerState& state, Clock::time_point now)
    {
        using namespace keyboard;
        Pad pad;
        const std::pair<brls::ControllerButton, std::uint32_t> map[] = {
            {brls::BUTTON_A, kA},       {brls::BUTTON_B, kB},       {brls::BUTTON_X, kX},
            {brls::BUTTON_Y, kY},       {brls::BUTTON_UP, kUp},     {brls::BUTTON_DOWN, kDown},
            {brls::BUTTON_LEFT, kLeft}, {brls::BUTTON_RIGHT, kRight}, {brls::BUTTON_START, kMenu},
            {brls::BUTTON_BACK, kView}, {brls::BUTTON_LB, kLB},     {brls::BUTTON_RB, kRB},
            {brls::BUTTON_LT, kLT},     {brls::BUTTON_RT, kRT},     {brls::BUTTON_LSB, kL3},
            {brls::BUTTON_RSB, kOther}, {brls::BUTTON_GUIDE, kOther}};
        for (const auto& [button, bit] : map)
            if (state.buttons[button])
                pad.buttons |= bit;
        pad.left_x = state.axes[brls::LEFT_X];
        pad.left_y = state.axes[brls::LEFT_Y];
        std::vector<TypedKey> typed;
        const auto action = keyboard_.Update(pad, now, typed);
        Apply(action, typed);
        // Start + Select close it too, as in a game.
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
        if (chord_.Update(state.buttons[brls::BUTTON_START], state.buttons[brls::BUTTON_BACK], !closing_, ms))
            Finish();
    }

    void ReadTouches(const std::vector<brls::RawTouchState>& touches, Clock::time_point now)
    {
        std::set<int> down;
        for (const auto& touch : touches)
        {
            if (!touch.pressed)
                continue;
            down.insert(touch.fingerId);
            // A finger already down when it opened is not its own.
            if (first_touches_)
                ignored_.insert(touch.fingerId);
            if (ignored_.count(touch.fingerId) != 0)
                continue;
            const float x = touch.position.x - area_[0], y = touch.position.y - area_[1];
            const auto id = static_cast<std::uint64_t>(touch.fingerId);
            if (fingers_.count(touch.fingerId) != 0)
            {
                touches_[touch.fingerId] = {x, y};
                keyboard_.TouchMove(id, x, y, Area());
                continue;
            }
            if (touches_.count(touch.fingerId) != 0)
                continue; // Beside the keyboard: it closes it when it lifts.
            touches_[touch.fingerId] = {x, y};
            std::vector<keyboard::TypedKey> typed;
            bool inside = false;
            const auto action = keyboard_.TouchDown(id, x, y, Area(), now, typed, inside);
            if (!inside)
                continue;
            fingers_.insert(touch.fingerId);
            Apply(action, typed);
            if (closing_)
                return;
        }
        first_touches_ = false;
        for (auto it = ignored_.begin(); it != ignored_.end();)
            it = down.count(*it) != 0 ? std::next(it) : ignored_.erase(it);
        for (auto it = touches_.begin(); it != touches_.end();)
        {
            if (down.count(it->first) != 0)
            {
                ++it;
                continue;
            }
            if (fingers_.erase(it->first) != 0)
            {
                std::vector<keyboard::TypedKey> none;
                Apply(keyboard_.TouchUp(static_cast<std::uint64_t>(it->first), it->second[0], it->second[1], Area()),
                      none);
            }
            else
            {
                // A tap beside the keyboard: the search is done.
                Finish();
            }
            it = touches_.erase(it);
            if (closing_)
                return;
        }
    }

    void Apply(KeyboardAction action, std::vector<keyboard::TypedKey>& typed)
    {
        bool edited = false;
        bool close = false;
        for (const auto& key : typed)
        {
            if (key.backspace && text_.empty())
            {
                // Delete with nothing left to delete: the keyboard hides,
                // as in LunaONE.
                close = true;
            }
            else if (key.backspace)
            {
                edited = true;
                DropLastCharacter(text_);
            }
            else if (text_.size() + key.text.size() <= kMaxSearchBytes)
            {
                text_ += key.text;
                edited = true;
            }
        }
        typed.clear();
        if (edited && changed_)
            changed_(text_);
        if (close || action == KeyboardAction::Submit || action == KeyboardAction::Close)
        {
            Finish();
        }
        else if (action == KeyboardAction::Moved)
        {
            look_changed_ = true;
        }
        else if (action != KeyboardAction::None)
        {
            // Steps of 10 %, as in a game: opacity 20 to 100 %, size 40 to 100 %.
            const bool size = action == KeyboardAction::Smaller || action == KeyboardAction::Larger;
            const bool more = action == KeyboardAction::Larger || action == KeyboardAction::LessTransparent;
            float& value = size ? scale_ : opacity_;
            const int percent = static_cast<int>(std::lround(value * 10)) * 10 + (more ? 10 : -10);
            value = static_cast<float>(std::clamp(percent, size ? 40 : 20, 100)) / 100.0f;
            look_changed_ = true;
            size_shown_ = size;
            look_shown_until_ = Clock::now() + std::chrono::milliseconds(1500);
        }
    }

    void Finish()
    {
        if (closing_)
            return;
        closing_ = true;
        keyboard_.Close();
        SaveLook();
    }

    // Closed: the buttons and fingers still down are let go first, so that
    // none of them reaches the menu underneath.
    void WaitForRelease(const brls::ControllerState& state, const std::vector<brls::RawTouchState>& touches)
    {
        for (int button = 0; button < brls::_BUTTON_MAX; ++button)
            if (state.buttons[button])
                return;
        for (const auto& touch : touches)
            if (touch.pressed)
                return;
        if (popping_)
            return;
        popping_ = true;
        // Not from inside draw(): popping deletes this view.
        brls::sync([alive = alive_, this] {
            if (!*alive)
                return;
            auto done = std::move(done_);
            const std::string text = text_;
            blocked_ = false;
            brls::Application::unblockInputs();
            brls::Application::popActivity(brls::TransitionAnimation::NONE, [done, text] {
                if (done)
                    done(text);
            });
        });
    }

    void SaveLook()
    {
        if (!look_changed_)
            return;
        look_changed_ = false;
        auto settings = LoadStreamSettings();
        settings.virtual_keyboard_size = static_cast<int>(std::lround(scale_ * 100));
        settings.virtual_keyboard_opacity = static_cast<int>(std::lround(opacity_ * 100));
        settings.virtual_keyboard_x = static_cast<int>(std::lround(keyboard_.Place().x * 100));
        settings.virtual_keyboard_y = static_cast<int>(std::lround(keyboard_.Place().y * 100));
        if (!SaveStreamSettings(settings))
            brls::Application::notify(Tr("Unable to save the keyboard settings"));
    }

    void Paint(NVGcontext* vg, Clock::time_point now)
    {
        const float x = area_[0], y = area_[1], width = area_[2], height = area_[3];
        nvgSave(vg);
        // The list stays visible underneath, filtered as you type.
        nvgBeginPath(vg);
        nvgRect(vg, x, y, width, height);
        nvgFillColor(vg, nvgRGBA(0, 0, 0, 110));
        nvgFill(vg);
        // The search's name, at the top.
        nvgFontFaceId(vg, Font(FontRole::Heading));
        nvgFontSize(vg, 20);
        const float title_width = nvgTextBounds(vg, 0, 0, title_.c_str(), nullptr, nullptr) + 40;
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x + (width - title_width) / 2, y + 14, title_width, 38, 19);
        nvgFillColor(vg, nvgRGBA(23, 17, 36, 235));
        nvgFill(vg);
        nvgStrokeColor(vg, Accent());
        nvgStrokeWidth(vg, 2);
        nvgStroke(vg);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        nvgFillColor(vg, Text());
        nvgText(vg, x + width / 2, y + 33, title_.c_str(), nullptr);

        auto view = keyboard_.View();
        view.text = text_;
        if (view.moving)
            view.hint = Tr("Drag to move the keyboard");
        else if (view.holding > 0)
            view.hint = Tr("Keep holding to move the keyboard");
        else if (now < look_shown_until_)
            view.hint = size_shown_ ? Tr("Keyboard size") + "  " + std::to_string(std::lround(scale_ * 100)) + " %"
                                    : Tr("Keyboard opacity") + "  " + std::to_string(std::lround(opacity_ * 100)) + " %";
        else
#if defined(NXNOW_MOBILE)
            // The menus follow "Swap A/B and X/Y" through Borealis.
            view.hint = input::FaceButtonsLegend(brls::Application::isSwapInputKeys(), Tr("Type"), Tr("Delete"),
                            Tr("Space"), Tr("Shift")) +
                        "    L3  @#&\nMenu  " + Tr("Search") + "    View  " + Tr("Close") + "    LB / RB  " +
                        Tr("Opacity") + "    LT / RT  " + Tr("Size");
#else
            // The menus follow "Swap A/B and X/Y" through Borealis.
            view.hint = input::FaceButtonsLegend(brls::Application::isSwapInputKeys(), Tr("Type"), Tr("Delete"),
                            Tr("Space"), Tr("Shift")) +
                        "    L3  @#&\n+  " + Tr("Search") + "    -  " + Tr("Close") + "    L / R  " + Tr("Opacity") +
                        "    ZL / ZR  " + Tr("Size");
#endif
        NanoVgCanvas canvas(vg, x, y);
        const auto area = Area();
        keyboard::PaintGameKeyboard(canvas, view, area.width, area.height, area.max_unit, area.scale, opacity_);
        nvgRestore(vg);
    }

    std::string title_;
    std::string text_;
    std::function<void(const std::string&)> changed_;
    std::function<void(const std::string&)> done_;
    keyboard::GameKeyboard keyboard_;
    input::KeyboardTapChord chord_;
    std::array<float, 4> area_ {0, 0, 1280, 720};
    std::set<int> fingers_;
    std::set<int> ignored_;
    bool first_touches_ = true;
    std::map<int, std::array<float, 2>> touches_;
    float scale_ = 1.0f;
    float opacity_ = 1.0f;
    bool look_changed_ = false;
    bool size_shown_ = false;
    Clock::time_point look_shown_until_ {};
    bool closing_ = false;
    bool popping_ = false;
    bool blocked_ = true;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};
} // namespace

bool PurpleKeyboardEnabled()
{
#if defined(PLATFORM_KNULLI)
    // A Knulli handheld has no system keyboard: the purple one is the only one.
    return true;
#elif defined(NXNOW_MOBILE)
    return LoadStreamSettings().virtual_keyboard;
#else
    return true;
#endif
}

void OpenPurpleKeyboard(const std::string& title, const std::string& text,
                        std::function<void(const std::string&)> changed,
                        std::function<void(const std::string&)> done)
{
    auto* view = new PurpleKeyboardView(title, text, std::move(changed), std::move(done));
    brls::Application::pushActivity(new brls::Activity(view), brls::TransitionAnimation::NONE);
}
} // namespace nxnow::ui
