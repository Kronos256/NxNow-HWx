#include "wow_chat_chord.hpp"
#include <cassert>

int main()
{
    using namespace nxnow::input;
    assert(UseWowChatKeyboard(true, false));   // in-game chat in gamepad mode
    assert(!UseWowChatKeyboard(true, true));   // sign-in fields in mouse mode
    assert(!UseWowChatKeyboard(false, false)); // other games: plain keyboard
    assert(!UseWowChatKeyboard(false, true));

    {
        // Start + Select tapped: once, when both are let go.
        KeyboardTapChord chord;
        assert(!chord.Update(true, false, true, 0));
        assert(!chord.Update(true, true, true, 50));
        assert(!chord.Update(true, true, true, 900));   // still held
        assert(!chord.Update(false, true, true, 950));  // one let go
        assert(chord.Update(false, false, true, 1000));
        assert(!chord.Update(false, false, true, 1100)); // once
        // Held 5 seconds (a session ends): no keyboard.
        assert(!chord.Update(true, true, true, 2000));
        assert(!chord.Update(true, true, true, 7000));
        assert(!chord.Update(false, false, true, 7100));
        // Let go while it could not act: nothing.
        assert(!chord.Update(true, true, true, 8000));
        assert(!chord.Update(false, false, false, 8100));
        // One button alone: nothing.
        assert(!chord.Update(true, false, true, 9000));
        assert(!chord.Update(false, false, true, 9100));
    }
}
