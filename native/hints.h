#pragma once

#include "settings.h"

namespace awl::hints {

// Call after polling live input. The SDL handle is borrowed for this call only.
void update(const Controls& controls, SDL_Gamepad* pad);
bool usingKeyboard();
std::string_view keyName(SDL_Scancode code);
std::string_view buttonName(SDL_Gamepad* pad, SDL_GamepadButton button);
std::string_view label(Control control);
std::string_view rightTriggerLabel();

} // namespace awl::hints
