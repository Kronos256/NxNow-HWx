#include "input/face_button_swap.hpp"
#include "controller_layout.hpp"

#include <cstdio>
#include <string>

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

using nxnow::input::FaceButtonsLegend;
using nxnow::input::PrintedFaceButton;
using nxnow::input::SwapsFaceButtons;

} // namespace

int main()
{
    Check(SwapsFaceButtons("Xbox"), "the Xbox layout swaps the menus");
    Check(!SwapsFaceButtons("Switch"), "the Switch layout keeps the letters");
    Check(!SwapsFaceButtons(""), "an unknown layout keeps the letters");

    Check(PrintedFaceButton('A', false) == 'A' && PrintedFaceButton('Y', false) == 'Y', "no swap: same letters");
    Check(PrintedFaceButton('A', true) == 'B' && PrintedFaceButton('B', true) == 'A', "swap: A and B");
    Check(PrintedFaceButton('X', true) == 'Y' && PrintedFaceButton('Y', true) == 'X', "swap: X and Y");
    Check(PrintedFaceButton('L', true) == 'L', "other buttons keep their names");

    Check(FaceButtonsLegend(false, "Type", "Delete", "Space", "Shift") ==
            "A  Type    B  Delete    X  Space    Y  Shift",
        "legend without swap");
    Check(FaceButtonsLegend(true, "Type", "Delete", "Space", "Shift") ==
            "B  Type    A  Delete    Y  Space    X  Shift",
        "legend with swap names the buttons that do it");

    // The keyboard legend agrees with what the keyboard does: in the game,
    // MapFaceButtons turns the printed B into the keyboard's A (Type).
    const auto face = nxnow::MapFaceButtons("Xbox", false, true, false, false);
    Check(face == nxnow::kXboxButtonA, "Xbox layout: the printed B types");
    Check(nxnow::MapFaceButtons("Switch", true, false, false, false) == nxnow::kXboxButtonA,
        "Switch layout: the printed A types");

    if (failures == 0)
        std::printf("face_button_swap: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
