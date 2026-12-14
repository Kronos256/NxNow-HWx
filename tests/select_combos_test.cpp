#include "input/select_combos.hpp"

#include <cstdio>

namespace
{

int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

using nxnow::input::PadButtons;
using nxnow::input::SelectCombos;

PadButtons Pad(bool select, bool lb = false, bool rb = false)
{
    PadButtons pad;
    pad.select = select;
    pad.lb = lb;
    pad.rb = rb;
    return pad;
}

}

int main()
{
    {
        SelectCombos combos;
        const auto off = combos.Update(Pad(true, true), false, false, 0);
        Check(off.buttons.select && off.buttons.lb && !off.buttons.l3, "turned off, nothing changes");
    }
    {
        SelectCombos combos;
        auto r = combos.Update(Pad(true), true, false, 0);
        Check(!r.buttons.select, "a new Select waits");
        r = combos.Update(Pad(true, true), true, false, 50);
        Check(!r.buttons.select && !r.buttons.lb && r.buttons.l3, "Select + L1 is L3, without Select");
        r = combos.Update(Pad(false, true), true, false, 100);
        Check(!r.buttons.select && !r.buttons.lb && r.buttons.l3, "L3 lasts while L1 is held");
        r = combos.Update(Pad(false), true, false, 150);
        Check(!r.buttons.select && !r.buttons.l3 && !r.buttons.lb, "all let go: nothing");
        r = combos.Update(Pad(false, true), true, false, 200);
        Check(r.buttons.lb && !r.buttons.l3, "L1 alone is L1 again");
    }
    {
        SelectCombos combos;
        combos.Update(Pad(true), true, false, 0);
        auto r = combos.Update(Pad(true, false, true), true, false, 30);
        Check(r.buttons.r3 && !r.buttons.rb && !r.buttons.select, "Select + R1 is R3");
    }
    {
        SelectCombos combos;
        combos.Update(Pad(true), true, false, 0);
        auto r = combos.Update(Pad(true), true, false, 100);
        Check(!r.buttons.select, "Select still waits");
        r = combos.Update(Pad(false), true, false, 150);
        Check(r.buttons.select, "a quick lone Select reaches the game when let go");
        r = combos.Update(Pad(false), true, false, 170);
        Check(!r.buttons.select, "for one report only");
    }
    {
        SelectCombos combos;
        combos.Update(Pad(true), true, false, 0);
        auto r = combos.Update(Pad(true), true, false, SelectCombos::kHoldMs);
        Check(r.buttons.select, "a held Select goes through");
        r = combos.Update(Pad(false), true, false, SelectCombos::kHoldMs + 50);
        Check(!r.buttons.select, "and is let go with the button");
    }
    {
        SelectCombos combos;
        combos.Update(Pad(true), true, false, 0);
        PadButtons with_a = Pad(true);
        with_a.other = true;
        auto r = combos.Update(with_a, true, false, 40);
        Check(r.buttons.select && r.buttons.other, "Select + A reaches the game as it is");
    }
    {
        SelectCombos combos;
        combos.Update(Pad(true), true, false, 0);
        PadButtons with_start = Pad(true);
        with_start.start = true;
        auto r = combos.Update(with_start, true, false, 40);
        Check(!r.buttons.select, "Start + Select stays NxNow's");
        r = combos.Update(Pad(false), true, false, 80);
        Check(!r.buttons.select, "and gives the game no Select tap");
    }
    {
        SelectCombos combos;
        combos.Update(Pad(false, true), true, false, 0);
        auto r = combos.Update(Pad(true, true), true, false, 30);
        Check(r.buttons.lb && !r.buttons.l3, "L1 held before Select stays L1");
    }
    {
        SelectCombos combos;
        PadButtons pad = Pad(true);
        combos.Update(pad, false, true, 0);
        pad.up = true;
        auto r = combos.Update(pad, false, true, 30);
        Check(r.dpad_buttons && r.buttons.up && !r.buttons.select, "Select + D-pad is the D-pad");
        pad.select = false;
        r = combos.Update(pad, false, true, 60);
        Check(r.dpad_buttons && !r.buttons.select, "while the direction is held");
        pad.up = false;
        r = combos.Update(pad, false, true, 90);
        Check(!r.dpad_buttons, "then the D-pad is the stick again");
        pad.left = true;
        r = combos.Update(pad, false, true, 120);
        Check(!r.dpad_buttons, "a direction alone moves the stick");
    }
    {
        SelectCombos combos;
        PadButtons pad = Pad(true);
        combos.Update(pad, true, false, 0);
        pad.up = true;
        auto r = combos.Update(pad, true, false, 30);
        Check(!r.dpad_buttons && r.buttons.select, "D-pad combination off: Select + D-pad go through");
    }

    {
        SelectCombos combos;
        PadButtons pad = Pad(true);
        combos.Update(pad, false, false, 0, true);
        pad.x = true;
        auto r = combos.Update(pad, false, false, 30, true);
        Check(r.right_stick.x && !r.buttons.x && !r.buttons.select, "Select + X pushes the right stick, without X or Select");
        pad.a = true;
        r = combos.Update(pad, false, false, 60, true);
        Check(r.right_stick.x && r.right_stick.a && !r.buttons.a, "a second button joins in");
        pad.select = false;
        r = combos.Update(pad, false, false, 90, true);
        Check(r.right_stick.x && r.right_stick.a && !r.buttons.select, "Select let go: the buttons held still push");
        pad.x = false;
        r = combos.Update(pad, false, false, 120, true);
        Check(!r.right_stick.x && r.right_stick.a, "a button let go stops pushing");
        pad.a = false;
        r = combos.Update(pad, false, false, 150, true);
        Check(!r.right_stick.a && !r.buttons.select, "all let go: nothing, and no Select tap");
        pad.b = true;
        r = combos.Update(pad, false, false, 180, true);
        Check(r.buttons.b && !r.right_stick.b, "B alone is B again");
    }
    {
        SelectCombos combos;
        PadButtons pad;
        pad.y = true;
        combos.Update(pad, false, false, 0, true);
        pad.select = true;
        auto r = combos.Update(pad, false, false, 30, true);
        Check(r.buttons.y && !r.right_stick.y && r.buttons.select, "Y held before Select stays Y, and Select goes through");
    }
    {
        SelectCombos combos;
        PadButtons pad = Pad(true);
        combos.Update(pad, true, false, 0, false);
        pad.b = true;
        auto r = combos.Update(pad, true, false, 30, false);
        Check(r.buttons.b && r.buttons.select && !r.right_stick.b, "right stick combination off: Select + B go through");
    }
    {
        using nxnow::input::FaceButtonsAsRightStick;
        using nxnow::input::FaceLayout;
        using nxnow::input::FaceStick;
        FaceStick face;
        face.x = true;
        auto s = FaceButtonsAsRightStick(face, FaceLayout::Nintendo, {});
        Check(s.x == 0.0f && s.y == -1.0f, "Nintendo: X, at the top, pushes up");
        s = FaceButtonsAsRightStick(face, FaceLayout::Xbox, {});
        Check(s.x == -1.0f && s.y == 0.0f, "Xbox: X, on the left, pushes left");
        face = {};
        face.a = true;
        s = FaceButtonsAsRightStick(face, FaceLayout::Nintendo, {});
        Check(s.x == 1.0f && s.y == 0.0f, "Nintendo: A pushes right");
        s = FaceButtonsAsRightStick(face, FaceLayout::Xbox, {});
        Check(s.x == 0.0f && s.y == 1.0f, "Xbox: A pushes down");
        face.b = true;
        s = FaceButtonsAsRightStick(face, FaceLayout::Nintendo, {});
        Check(s.x > 0.7f && s.x < 0.71f && s.y > 0.7f && s.y < 0.71f, "Nintendo: A + B, down-right");
        s = FaceButtonsAsRightStick({}, FaceLayout::Nintendo, {0.25f, -0.5f});
        Check(s.x == 0.25f && s.y == -0.5f, "no button: the real stick");
    }

    if (failures == 0)
        std::puts("select combos: ok");
    return failures == 0 ? 0 : 1;
}
