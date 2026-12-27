#ifndef GAME_FISH_RECORD_H
#define GAME_FISH_RECORD_H

#include "dolphin/types.h"

struct FishRecord {
    s32 item;
    s32 species;
    f32 reelTime;
    f32 scale;
    s16 minWait;
    s16 maxWait;
    s16 minNibbles;
    s16 maxNibbles;
    s16 field18;
    s16 weight;
};

extern "C" {
const s16* GetFishSpeciesWeights(s32 species);
const FishRecord* GetFishRecord(s32 fishIndex);
}

#endif
