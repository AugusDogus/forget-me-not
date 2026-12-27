#ifndef DOLPHIN_GX_IMMEDIATE_H
#define DOLPHIN_GX_IMMEDIATE_H

#include "dolphin/types.h"

#if defined(__MWERKS__) || defined(AWL_HOST)
#include "dolphin/gx/GXVert.h"

static inline void GXPosition2s16(s16 x, s16 y) {
    GXWGFifo.s16 = x;
    GXWGFifo.s16 = y;
}
#else
// A host can capture submissions without writing to the GameCube FIFO.
void GXPosition2s16(s16 x, s16 y);
void GXPosition2f32(f32 x, f32 y);
void GXPosition3s16(s16 x, s16 y, s16 z);
void GXColor1u32(u32 color);
void GXTexCoord2f32(f32 s, f32 t);
#endif

#endif
