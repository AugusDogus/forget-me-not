#pragma once

#include "dolphin/types.h"

#include <span>

namespace awl::audio {
// Both sources submit interleaved, native-endian stereo on the game thread.
void movie(std::span<const s16> samples, u32 rate);
void disc(std::span<const s16> samples, u32 rate);
void stopMovie();
void stopDisc();
} // namespace awl::audio
