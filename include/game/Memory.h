#ifndef GAME_MEMORY_H
#define GAME_MEMORY_H

#include "dolphin/types.h"

#ifdef __MWERKS__
typedef unsigned long size_t;
#else
#include <stddef.h>
#endif

void* operator new(size_t size, const char* file, long line);
void* operator new[](size_t size, const char* file, long line);

void* Allocate(u32 size, const char* file, s32 line);
void Release(void* block);

class Memory {
public:
    static void Initialize();
    static void InitializeWithArena(unsigned char* lo, unsigned long loSize,
                                    unsigned char* hi, unsigned long hiSize);
};

#endif
