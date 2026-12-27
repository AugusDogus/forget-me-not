#pragma once

#include "dolphin/types.h"

#include <span>

namespace awl::audio {
// Player preferences in percent, independent of the game's own volume fades.
void setLevels(int master, int music, int effects);
void pause(bool paused);

// Both sources submit interleaved, native-endian stereo on the game thread.
void movie(std::span<const s16> samples, u32 rate);
void disc(std::span<const s16> samples, u32 rate);
void stopMovie();
void stopDisc();
} // namespace awl::audio
