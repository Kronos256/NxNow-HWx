// SPDX-License-Identifier: GPL-3.0-only
// The purple keyboard (input/game_keyboard) in the menus, as in LunaONE and
// LunaNX: the searches of the library, the catalog and the Search tab are
// typed with the controller or a finger, and what is typed filters the list
// behind it at once, so the game found is chosen with the controller.
#pragma once

#include <functional>
#include <string>

namespace nxnow::ui
{
// False where Settings › Virtual keyboard turned it off (phones, tablets and
// TVs): the system keyboard then.
bool PurpleKeyboardEnabled();

// Opens the purple keyboard over the screen. changed: the text after each
// key (empty: nothing to filter as you type). done: once it closes (Menu,
// View, OK, Start + Select, or a tap beside it), with the text typed.
void OpenPurpleKeyboard(const std::string& title, const std::string& text,
                        std::function<void(const std::string&)> changed,
                        std::function<void(const std::string&)> done);
} // namespace nxnow::ui
