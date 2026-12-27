#pragma once

#include "dolphin/types.h"

// The native decoder needs the bounds of the compressed component and
// output planes in place of the console's locked-cache scratch space.
struct THPVideoWork {
    u32 size;
    u32 width;
    u32 height;
};

struct THPAudioWork {
    u32 size;
    u32 maxSamples;
    u32 channels;
    u32 frequency;
};

extern "C" {
BOOL THPInit();
s32 THPVideoDecode(void* data, void* y, void* u, void* v, void* work);
// Output is interleaved stereo. The capacity and result count sample pairs.
u32 THPAudioDecode(s16* output, const u8* data, const THPAudioWork* work);
void THPSubmitAudio(const s16* data, u32 samples, u32 rate);
void THPStopAudio();
}
