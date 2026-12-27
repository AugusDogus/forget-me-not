#include "game/Animation.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXTev.h"

struct MotionBlend {
    u32 elapsed, duration;
    Playback* player;
    Playback* previous;
    Playback* older;
    f32 weight;
    u32 depth;
    u8 reserved[0x3C - 0x1C];
    virtual ~MotionBlend();
};

MotionBlend::~MotionBlend() {
    DestroyPlayback(&older);
    DestroyPlayback(&previous);
    DestroyPlayback(&player);
}

extern "C" {
extern u32 swappedStages;

void RestoreTevStageSwaps() {
    if (swappedStages != 0) {
        int stage = 0;
        while (swappedStages != 0) {
            if (swappedStages & 1) {
                GXSetTevSwapMode(static_cast<GXTevStageID>(stage), GX_TEV_SWAP0, GX_TEV_SWAP0);
            }
            swappedStages >>= 1;
            ++stage;
        }
    }
}
}
