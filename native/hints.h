#pragma once

#include "settings.h"

namespace awl::hints {

// Call after polling live input. The SDL handle is borrowed for this call only.
void update(const Controls& controls, SDL_Gamepad* pad);
std::string_view label(Control control);

} // namespace awl::hints
