#include "game/TevSetup.h"
#include "dolphin/gx/GXTev.h"

#ifdef AWL_HOST
u32 swappedStages;
#else
static u32 swappedStages;
#endif

void SetStageSwap(GXTevStageID stage, GXTevSwapSel raster, GXTevSwapSel texture) {
    // Only the lower eight stages participate in the game's swap cache.
    u32 masks[16] = {1, 2, 4, 8, 16, 32, 64, 128};
    if (raster == GX_TEV_SWAP0 && texture == GX_TEV_SWAP0) {
        if (swappedStages & masks[stage]) {
            GXSetTevSwapMode(stage, raster, texture);
            swappedStages &= ~masks[stage];
        }
    } else {
        GXSetTevSwapMode(stage, raster, texture);
        swappedStages |= masks[stage];
    }
}
