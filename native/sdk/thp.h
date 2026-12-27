#pragma once

#include "dolphin/types.h"

// The native decoder needs the bounds of the compressed component and
// output planes in place of the console's locked-cache scratch space.
struct THPVideoWork {
    u32 size;
    u32 width;
    u32 height;
};

extern "C" {
BOOL THPInit();
s32 THPVideoDecode(void* data, void* y, void* u, void* v, void* work);
u32 THPAudioDecode(s16* output, u8* data, s32 interleaved);
}
