#pragma once

#include <string_view>

namespace awl::hints {

enum class Family { Keyboard, Generic, Xbox, Nintendo, GameCube, PlayStation };
inline constexpr unsigned size = 128;

// A permanent, GX-aligned, tiled GX_TF_RGBA8 image, or nullptr for an unsupported label.
const void* picture(Family family, std::string_view label);

} // namespace awl::hints
