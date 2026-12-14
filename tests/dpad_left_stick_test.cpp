#include "input/dpad_left_stick.hpp"

#include <cassert>
#include <cmath>

using nxnow::input::DpadAsLeftStick;
using nxnow::input::LeftStick;

namespace
{

bool Near(float a, float b)
{
    return std::fabs(a - b) < 0.001f;
}

// Released, the D-pad leaves the stick as it is.
void ReleasedKeepsTheStick()
{
    const auto stick = DpadAsLeftStick(false, false, false, false, {0.25f, -0.5f});
    assert(Near(stick.x, 0.25f) && Near(stick.y, -0.5f));
}

// Each direction pushes the stick all the way, up being negative.
void DirectionsPushAllTheWay()
{
    auto stick = DpadAsLeftStick(true, false, false, false, {});
    assert(Near(stick.x, 0.0f) && Near(stick.y, -1.0f));
    stick = DpadAsLeftStick(false, true, false, false, {});
    assert(Near(stick.x, 0.0f) && Near(stick.y, 1.0f));
    stick = DpadAsLeftStick(false, false, true, false, {});
    assert(Near(stick.x, -1.0f) && Near(stick.y, 0.0f));
    stick = DpadAsLeftStick(false, false, false, true, {});
    assert(Near(stick.x, 1.0f) && Near(stick.y, 0.0f));
}

// A diagonal goes as far as a real stick's, not to the square's corner.
void DiagonalStaysOnTheCircle()
{
    const auto stick = DpadAsLeftStick(true, false, false, true, {});
    assert(Near(stick.x, 0.7071f) && Near(stick.y, -0.7071f));
    assert(Near(std::sqrt(stick.x * stick.x + stick.y * stick.y), 1.0f));
}

// Opposite directions cancel out.
void OppositesCancel()
{
    const auto stick = DpadAsLeftStick(true, true, true, true, {0.1f, 0.2f});
    assert(Near(stick.x, 0.1f) && Near(stick.y, 0.2f));
}

// A real stick pushed too adds up, within the stick's range.
void RealStickAddsUp()
{
    const auto stick = DpadAsLeftStick(false, false, false, true, {0.6f, 0.3f});
    assert(Near(stick.x, 1.0f) && Near(stick.y, 0.3f));
    const auto back = DpadAsLeftStick(false, false, true, false, {0.6f, 0.0f});
    assert(Near(back.x, -0.4f));
}

} // namespace

int main()
{
    ReleasedKeepsTheStick();
    DirectionsPushAllTheWay();
    DiagonalStaysOnTheCircle();
    OppositesCancel();
    RealStickAddsUp();
    return 0;
}
