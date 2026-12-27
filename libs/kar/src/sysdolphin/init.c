#include <sysdolphin/initialize.h>

extern OSHeapHandle HSD_CurrentHeap;

void* HSD_HeapLo;
void* HSD_HeapHi;
u32 HSD_CacheInvalidateFlags;
HSD_RenderPass HSD_CurrentRenderPass;

OSHeapHandle HSD_GetHeap(void)
{
    return HSD_CurrentHeap;
}

void HSD_GetNextArena(void** lo, void** hi)
{
    if (lo != NULL) {
        *lo = HSD_HeapLo;
    }
    if (hi != NULL) {
        *hi = HSD_HeapHi;
    }
}

HSD_RenderPass HSD_GetCurrentRenderPass(void)
{
    return HSD_CurrentRenderPass;
}

void HSD_NeedCacheInvalidate(u32 flags)
{
    HSD_CacheInvalidateFlags |= flags;
}
