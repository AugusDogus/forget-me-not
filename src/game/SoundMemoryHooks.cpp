#include "dolphin/types.h"

extern "C" {
void* AllocateKernelArray(u32 size);
void FreeKernelArray(void* data);
}

extern void* (*const allocateSoundMemory)(u32) = AllocateKernelArray;
extern void (*const releaseSoundMemory)(void*) = FreeKernelArray;
