#include <sysdolphin/memory.h>

extern void FreeKernelArray(void* ptr);
extern void* AllocateKernelArray(u32 size);

void HSD_Free(void* ptr)
{
    FreeKernelArray(ptr);
}

void* HSD_MemAlloc(u32 size)
{
    return AllocateKernelArray(size);
}
