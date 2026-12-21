#pragma once

#include "input/dpad_left_stick.hpp"

#include <cstdint>

namespace nxnow::input
{

// Select combinations from the settings, for handhelds without sticks:
// - Select + L1 / R1 (View + LB / RB): L3 / R3, the stick clicks;
// - Select + D-pad: the real D-pad, while "D-pad as left stick" is on;
// - Select + A / B / X / Y: the right stick, each button pushing it toward
//   its place on the controller (FaceButtonsAsRightStick).
// The menus, NxNow's own shortcuts and the purple keyboard read the
// controller before this: only what the game gets changes.
//
// Select itself still reaches the game: a quick press is handed over as a
// tap when it is let go, and a press held longer than kHoldMs, or joined by
// any other button, goes through as it is. A Select used for a combination
// never reaches the game, and neither does one joined by Start (NxNow's
// keyboard and exit shortcut).
struct PadButtons
{
    bool select = false;
    bool start = false;
    bool lb = false;
    bool rb = false;
    bool l3 = false;
    bool r3 = false;
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool a = false;
    bool b = false;
    bool x = false;
    bool y = false;
    // Any other button: the triggers, Guide.
    bool other = false;
};

// A, B, X and Y pushing the right stick this frame.
struct FaceStick
{
    bool a = false;
    bool b = false;
    bool x = false;
    bool y = false;
};

struct SelectComboResult
{
    PadButtons buttons; // what the game gets
    bool dpad_buttons = false; // the D-pad stays the D-pad this frame
    FaceStick right_stick; // taken from the buttons, for the right stick
};

// Where the controller puts each letter. Nintendo: A on the right, B at the
// bottom, X at the top, Y on the left (the Switch, Knulli's built-in
// controls). Xbox: A at the bottom, B on the right, X on the left, Y at the
// top (SDL gives every other controller by place, as an Xbox one).
enum class FaceLayout
{
    Nintendo,
    Xbox,
};

// The right stick pushed toward the places of the buttons in FaceStick; two
// buttons side by side make a diagonal, as the D-pad does for the left stick.
inline LeftStick FaceButtonsAsRightStick(const FaceStick& face, FaceLayout layout, LeftStick stick)
{
    const bool nintendo = layout == FaceLayout::Nintendo;
    const bool up = nintendo ? face.x : face.y;
    const bool down = nintendo ? face.b : face.a;
    const bool left = nintendo ? face.y : face.x;
    const bool right = nintendo ? face.a : face.b;
    return DpadAsLeftStick(up, down, left, right, stick);
}

class SelectCombos
{
  public:
    static constexpr std::int64_t kHoldMs = 400;

    // stick_clicks: Select + L1 / R1 give L3 / R3. dpad_buttons: Select +
    // D-pad give the D-pad (only asked while the D-pad is the left stick).
    // face_stick: Select + A / B / X / Y give the right stick.
    SelectComboResult Update(const PadButtons& in, bool stick_clicks, bool dpad_buttons, std::int64_t now_ms,
                             bool face_stick = false)
    {
        SelectComboResult result {in, false, {}};
        if (!stick_clicks && !dpad_buttons && !face_stick)
        {
            *this = {};
            return result;
        }
        PadButtons& out = result.buttons;

        // A bumper pressed while Select is down is a stick click until it is
        // let go, Select released or not.
        const bool lb_pressed = in.lb && !was_.lb;
        const bool rb_pressed = in.rb && !was_.rb;
        if (!in.lb)
            lb_click_ = false;
        else if (in.select && lb_pressed && stick_clicks)
            lb_click_ = true;
        if (!in.rb)
            rb_click_ = false;
        else if (in.select && rb_pressed && stick_clicks)
            rb_click_ = true;

        const bool any_dpad = in.up || in.down || in.left || in.right;
        const bool dpad_pressed = (in.up && !was_.up) || (in.down && !was_.down) ||
            (in.left && !was_.left) || (in.right && !was_.right);
        if (!any_dpad)
            dpad_raw_ = false;
        else if (in.select && dpad_pressed && dpad_buttons)
            dpad_raw_ = true;

        // A face button pressed while Select is down pushes the right stick
        // until it is let go, Select released or not.
        const bool a_pressed = in.a && !was_.a;
        const bool b_pressed = in.b && !was_.b;
        const bool x_pressed = in.x && !was_.x;
        const bool y_pressed = in.y && !was_.y;
        const auto hold_face = [&](bool down, bool pressed, bool& stick) {
            if (!down)
                stick = false;
            else if (in.select && pressed && face_stick)
                stick = true;
        };
        hold_face(in.a, a_pressed, stick_.a);
        hold_face(in.b, b_pressed, stick_.b);
        hold_face(in.x, x_pressed, stick_.x);
        hold_face(in.y, y_pressed, stick_.y);
        const bool face_combination = (stick_.a && a_pressed) || (stick_.b && b_pressed) ||
            (stick_.x && x_pressed) || (stick_.y && y_pressed);
        // Face buttons the game gets: they let Select through, as any button.
        const bool face_for_game = (in.a && !stick_.a) || (in.b && !stick_.b) ||
            (in.x && !stick_.x) || (in.y && !stick_.y);

        if (in.select)
        {
            if (!was_.select)
            {
                phase_ = Phase::Pending;
                select_since_ms_ = now_ms;
            }
            const bool combination = (lb_click_ && lb_pressed) || (rb_click_ && rb_pressed) ||
                (dpad_raw_ && dpad_pressed) || face_combination;
            if (combination)
                phase_ = Phase::Combination;
            else if (phase_ == Phase::Pending)
            {
                if (in.start)
                    phase_ = Phase::Swallowed;
                else if (in.other || face_for_game || lb_pressed || rb_pressed || dpad_pressed ||
                         now_ms - select_since_ms_ >= kHoldMs)
                    phase_ = Phase::Through;
            }
            out.select = phase_ == Phase::Through;
        }
        else
        {
            // A quick lone press: the game gets it now, for one report.
            out.select = was_.select && phase_ == Phase::Pending;
            phase_ = Phase::Idle;
        }

        if (lb_click_)
        {
            out.lb = false;
            out.l3 = true;
        }
        if (rb_click_)
        {
            out.rb = false;
            out.r3 = true;
        }
        out.a = in.a && !stick_.a;
        out.b = in.b && !stick_.b;
        out.x = in.x && !stick_.x;
        out.y = in.y && !stick_.y;
        result.right_stick = stick_;
        result.dpad_buttons = dpad_raw_;
        was_ = in;
        return result;
    }

  private:
    enum class Phase
    {
        Idle,
        Pending, // Select down, kept from the game for now
        Through, // the game gets Select as it is
        Combination, // used for a combination: never the game's
        Swallowed, // NxNow's Start + Select
    };

    PadButtons was_;
    Phase phase_ = Phase::Idle;
    std::int64_t select_since_ms_ = 0;
    bool lb_click_ = false;
    bool rb_click_ = false;
    bool dpad_raw_ = false;
    FaceStick stick_;
};

} // namespace nxnow::input
