#ifndef GAME_HIGH_QUALITY_REVERB_H
#define GAME_HIGH_QUALITY_REVERB_H

#include "dolphin/types.h"

struct HighQualityReverb {
    u8 work[0x1C4];
    bool disabled;
    f32 coloration;
    f32 mix;
    f32 time;
    f32 damping;
    f32 preDelay;
    f32 crosstalk;
};

#endif
