#pragma once

#include <cstdint>

namespace nxnow::input
{
struct WowChatDecision
{
    bool open = false;
    bool capture = false;
    bool tap_r3 = false;
};

// The WoW chat keyboard presses Enter to open the chat box. That would submit
// the Battle.net sign-in form, which is filled in mouse mode, so mouse mode
// gets the plain keyboard and gamepad mode keeps the in-game chat keyboard.
inline bool UseWowChatKeyboard(bool wow_session, bool mouse_mode)
{
    return wow_session && !mouse_mode;
}

// Start + Select (Menu + View, + and − on a Switch) pressed together and
// let go before the 5 seconds that end a session open the keyboard, or
// close it. It acts once both are let go.
class KeyboardTapChord
{
  public:
    static constexpr std::int64_t kHoldLimitMs = 5000;

    bool Update(bool start, bool select, bool enabled, std::int64_t now_ms)
    {
        if (start && select && since_ms_ < 0)
            since_ms_ = now_ms;
        if (since_ms_ < 0 || start || select)
            return false;
        const bool tap = now_ms - since_ms_ < kHoldLimitMs;
        since_ms_ = -1;
        return tap && enabled;
    }

  private:
    std::int64_t since_ms_ = -1;
};
}
