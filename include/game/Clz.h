#ifndef GAME_CLZ_H
#define GAME_CLZ_H

#include "dolphin/types.h"

struct ClzHeader {
    u8 magic[3];
    u8 version;
    u32 size;
    u32 stride;
};

// As on the console these functions expect complete, validated game resources.
u32 ClzSize(const void* data);
int IsClz(const ClzHeader* header, u8 version);
u32 DecodeClz(void* dest, const void* data);

#endif
