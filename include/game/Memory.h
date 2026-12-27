#ifndef GAME_MEMORY_H
#define GAME_MEMORY_H

#include "dolphin/types.h"

#ifdef __MWERKS__
typedef unsigned long size_t;
#else
#include <stddef.h>
#endif

#ifdef AWL_HOST
// The retail allocator returns NULL on exhaustion. Skip the constructor then.
void* operator new(size_t size, const char* file, long line) throw();
void* operator new[](size_t size, const char* file, long line) throw();
#else
void* operator new(size_t size, const char* file, long line);
void* operator new[](size_t size, const char* file, long line);
#endif

void* Allocate(u32 size, const char* file, s32 line);
void Release(void* block);

class Memory {
public:
    static void Initialize();
    static void InitializeWithArena(unsigned char* lo, u32 loSize, unsigned char* hi, u32 hiSize);
};

#endif
