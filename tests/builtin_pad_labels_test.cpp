#include "input/builtin_pad_labels.hpp"

#include <cassert>
#include <string>

int main()
{
    using nxnow::input::BuiltInPadByLabels;

    // Knulli's line for the RG35XX Plus: the printed A (button 3 in its own
    // menu) becomes SDL's A again, and X (6) and Y (5) their letters.
    const std::string rg35xx =
        "19000000010000000100000000010000,Anbernic RG35XX-Plus Controller,platform:Linux,b:b3,a:b4,"
        "dpdown:h0.4,leftx:a0,lefty:a1,lefttrigger:b13,dpleft:h0.8,rightshoulder:b8,leftshoulder:b7,"
        "righttrigger:b14,dpright:h0.2,back:b9,start:b10,dpup:h0.1,y:b6,x:b5,guide:b11,";
    const std::string labels =
        "19000000010000000100000000010000,Anbernic RG35XX-Plus Controller,platform:Linux,a:b3,b:b4,"
        "dpdown:h0.4,leftx:a0,lefty:a1,lefttrigger:b13,dpleft:h0.8,rightshoulder:b8,leftshoulder:b7,"
        "righttrigger:b14,dpright:h0.2,back:b9,start:b10,dpup:h0.1,x:b6,y:b5,guide:b11,";
    assert(BuiltInPadByLabels(rg35xx) == labels);

    // A Bluetooth Xbox controller (bus 0x05) keeps its mapping, and so does
    // the name of a built-in pad, even with letters and colons.
    const std::string xbox = "050000005e040000e002000030110000,Xbox Wireless Controller,a:b0,b:b1,x:b3,y:b4,platform:Linux,";
    assert(BuiltInPadByLabels(xbox) == xbox);
    assert(BuiltInPadByLabels(xbox + "\n" + rg35xx) == xbox + "\n" + labels);
    assert(BuiltInPadByLabels(rg35xx + "\n") == labels + "\n");
    const std::string named = "19000000aaaa,b:x pad,a:b1,b:b0,";
    assert(BuiltInPadByLabels(named) == "19000000aaaa,b:x pad,b:b1,a:b0,");

    // Trigger and stick fields ("lefttrigger", "leftx") are not face buttons.
    assert(BuiltInPadByLabels("19000000,pad,leftx:a0,back:b9,") == "19000000,pad,leftx:a0,back:b9,");
    assert(BuiltInPadByLabels("").empty());
    return 0;
}
