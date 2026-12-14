#pragma once

#include <cstdint>

namespace nxnow::input
{

// Select combinations from the settings, for handhelds without sticks:
// - Select + L1 / R1 (View + LB / RB): L3 / R3, the stick clicks;
// - Select + D-pad: the real D-pad, while "D-pad as left stick" is on.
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
    // Any other button: A, B, X, Y, the triggers, Guide.
    bool other = false;
};

struct SelectComboResult
{
    PadButtons buttons; // what the game gets
    bool dpad_buttons = false; // the D-pad stays the D-pad this frame
};

class SelectCombos
{
  public:
    static constexpr std::int64_t kHoldMs = 400;

    // stick_clicks: Select + L1 / R1 give L3 / R3. dpad_buttons: Select +
    // D-pad give the D-pad (only asked while the D-pad is the left stick).
    SelectComboResult Update(const PadButtons& in, bool stick_clicks, bool dpad_buttons, std::int64_t now_ms)
    {
        SelectComboResult result {in, false};
        if (!stick_clicks && !dpad_buttons)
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

        if (in.select)
        {
            if (!was_.select)
            {
                phase_ = Phase::Pending;
                select_since_ms_ = now_ms;
            }
            const bool combination = (lb_click_ && lb_pressed) || (rb_click_ && rb_pressed) ||
                (dpad_raw_ && dpad_pressed);
            if (combination)
                phase_ = Phase::Combination;
            else if (phase_ == Phase::Pending)
            {
                if (in.start)
                    phase_ = Phase::Swallowed;
                else if (in.other || lb_pressed || rb_pressed || dpad_pressed ||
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
};

} // namespace nxnow::input
