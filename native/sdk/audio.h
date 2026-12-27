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

// Offline playback uses the same SDL conversion and gain as a device. Read
// interleaved stereo at the mixer rate (32 kHz), returning pairs or -1 on error.
int readMovie(std::span<s16> stereo);
int readDisc(std::span<s16> stereo);
} // namespace awl::audio
