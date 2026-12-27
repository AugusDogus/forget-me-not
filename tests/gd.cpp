// Exercise the SDK's actual big-endian command writers on host memory.
// These are the same ttyd sources used in the matching build. See THIRD_PARTY.md.
#include <cassert>
#include <cstdint>

#include "dolphin/types.h"

typedef f32 Mtx44[4][4];
#define ASSERTMSGLINE(line, condition, msg) ((void)0)
#define ASSERTLINE(line, condition) ((void)0)
// Map host addresses into the 32 MiB physical window used for GameCube main memory.
#define OSCachedToPhysical(p) (static_cast<u32>(reinterpret_cast<uintptr_t>(p)) & 0x01FFFFFF)
#define __cntlzw(value) __builtin_clz(value)

#define AWL_STATE_CONVERT
#include <gd/GDGeometry.c>
#include <gd/GDTransform.c>
#include <gd/GDLight.c>
#include <gd/GDTev.c>
#include <gd/GDTexture.c>

GDLObj* __GDCurrentDL;

void GDInitGDLObj(GDLObj* dl, void* start, u32 length) {
    dl->start = dl->ptr = static_cast<u8*>(start);
    dl->length = length;
    dl->top = dl->start + length;
}

void GDPadCurr32() {
    while ((__GDCurrentDL->ptr - __GDCurrentDL->start) & 31) {
        GDWrite_u8(0);
    }
}

void GDOverflowed() {
    assert(false && "display list exceeded its scratch buffer");
}
