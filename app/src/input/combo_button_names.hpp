#pragma once

#include <string>

#if defined(__SWITCH__)
#elif defined(NXNOW_SDL2)
#include <SDL2/SDL.h>
#elif defined(NXNOW_MOBILE)
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_stdinc.h>
#endif

namespace nxnow::input
{

// Select, L1 and R1 as the controller in hand prints them, for the settings
// of the Select combinations (select_combos.hpp).
struct ComboButtonNames
{
    std::string select;
    std::string left_bumper;
    std::string right_bumper;
};

enum class PadFamily
{
    Other,
    Xbox,
    PlayStation3,
    PlayStation4,
    PlayStation5,
    Nintendo,
};

inline ComboButtonNames ComboButtonNamesFor(PadFamily family)
{
    switch (family)
    {
    case PadFamily::Xbox:
        return {"View", "LB", "RB"};
    case PadFamily::PlayStation4:
        return {"Share", "L1", "R1"};
    case PadFamily::PlayStation5:
        return {"Create", "L1", "R1"};
    case PadFamily::Nintendo:
        return {"−", "L", "R"};
    case PadFamily::PlayStation3:
    case PadFamily::Other:
        break;
    }
    return {"Select", "L1", "R1"};
}

// The first controller connected; a handheld's own controls or an unknown
// pad: Select, L1, R1.
inline ComboButtonNames ControllerComboButtonNames()
{
#if defined(__SWITCH__)
    return ComboButtonNamesFor(PadFamily::Nintendo);
#elif defined(NXNOW_SDL2)
    for (int index = 0; index < SDL_NumJoysticks(); ++index)
    {
        if (!SDL_IsGameController(index))
            continue;
        switch (SDL_GameControllerTypeForIndex(index))
        {
        case SDL_CONTROLLER_TYPE_XBOX360:
        case SDL_CONTROLLER_TYPE_XBOXONE:
            return ComboButtonNamesFor(PadFamily::Xbox);
        case SDL_CONTROLLER_TYPE_PS3:
            return ComboButtonNamesFor(PadFamily::PlayStation3);
        case SDL_CONTROLLER_TYPE_PS4:
            return ComboButtonNamesFor(PadFamily::PlayStation4);
        case SDL_CONTROLLER_TYPE_PS5:
            return ComboButtonNamesFor(PadFamily::PlayStation5);
        case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
            return ComboButtonNamesFor(PadFamily::Nintendo);
        default:
            return ComboButtonNamesFor(PadFamily::Other);
        }
    }
    return ComboButtonNamesFor(PadFamily::Other);
#elif defined(NXNOW_MOBILE)
    int count = 0;
    SDL_JoystickID* pads = SDL_GetGamepads(&count);
    PadFamily family = PadFamily::Other;
    if (pads && count > 0)
    {
        switch (SDL_GetGamepadTypeForID(pads[0]))
        {
        case SDL_GAMEPAD_TYPE_XBOX360:
        case SDL_GAMEPAD_TYPE_XBOXONE:
            family = PadFamily::Xbox;
            break;
        case SDL_GAMEPAD_TYPE_PS3:
            family = PadFamily::PlayStation3;
            break;
        case SDL_GAMEPAD_TYPE_PS4:
            family = PadFamily::PlayStation4;
            break;
        case SDL_GAMEPAD_TYPE_PS5:
            family = PadFamily::PlayStation5;
            break;
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
            family = PadFamily::Nintendo;
            break;
        default:
            break;
        }
    }
    SDL_free(pads);
    return ComboButtonNamesFor(family);
#else
    // Desktop builds: NxNow names the buttons as an Xbox controller does.
    return ComboButtonNamesFor(PadFamily::Xbox);
#endif
}

} // namespace nxnow::input
