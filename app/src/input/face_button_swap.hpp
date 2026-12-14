#pragma once

#include <string>

namespace nxnow::input
{

// "Swap A/B and X/Y" (on the Switch, "Xbox mapping") is the "Xbox" controller
// layout. It swaps the buttons the game gets and, through Borealis's
// setSwapInputKeys, NxNow's own menus and keyboards: the button printed B
// then does what A does, and Y what X does.
inline bool SwapsFaceButtons(const std::string& controller_layout)
{
    return controller_layout == "Xbox";
}

// The printed letter of the button that does the job of `letter`.
inline char PrintedFaceButton(char letter, bool swapped)
{
    if (!swapped)
        return letter;
    switch (letter)
    {
    case 'A': return 'B';
    case 'B': return 'A';
    case 'X': return 'Y';
    case 'Y': return 'X';
    default: return letter;
    }
}

// The purple keyboard's legend, "A  Type    B  Delete    X  Space    Y  Shift",
// with the letters of the buttons that do it.
inline std::string FaceButtonsLegend(bool swapped, const std::string& type, const std::string& erase,
    const std::string& space, const std::string& shift)
{
    const auto key = [swapped](char letter) { return std::string(1, PrintedFaceButton(letter, swapped)); };
    return key('A') + "  " + type + "    " + key('B') + "  " + erase + "    " + key('X') + "  " + space + "    " +
        key('Y') + "  " + shift;
}

} // namespace nxnow::input
