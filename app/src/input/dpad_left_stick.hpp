#pragma once

#include <algorithm>

namespace nxnow::input
{

// "D-pad as left stick" in the settings, for a controller without sticks
// (a Super Nintendo style pad): the game gets the D-pad as its left stick,
// and no D-pad. The menus, the shortcuts and the purple keyboard read the
// controller before this, so they keep the D-pad.
struct LeftStick
{
    float x = 0.0f; // -1 left, 1 right
    float y = 0.0f; // -1 up, 1 down
};

// A diagonal reaches as far as a real stick's (0.707 on each axis); a stick
// that is also pushed adds to the D-pad, within the stick's range.
inline LeftStick DpadAsLeftStick(bool up, bool down, bool left, bool right, LeftStick stick)
{
    const float dx = static_cast<float>(right) - static_cast<float>(left);
    const float dy = static_cast<float>(down) - static_cast<float>(up);
    if (dx == 0.0f && dy == 0.0f)
        return stick;
    const float reach = dx != 0.0f && dy != 0.0f ? 0.70710678f : 1.0f;
    return {std::clamp(stick.x + dx * reach, -1.0f, 1.0f), std::clamp(stick.y + dy * reach, -1.0f, 1.0f)};
}

} // namespace nxnow::input
