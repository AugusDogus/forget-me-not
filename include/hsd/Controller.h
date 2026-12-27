#ifndef HSD_CONTROLLER_H
#define HSD_CONTROLLER_H

#include "dolphin/types.h"

// This build uses the HAL controller library with a 52-byte sample queue.
struct PadSample {
    u8 data[52];
};

struct RumbleEntry {
    u8 data[32];
};

struct PadLibData {
    u8 queueState[8];
    PadSample* queue;
    s32 repeatStart;
    s32 repeatInterval;
    u8 adcType;
    u8 adcThreshold;
    u8 threshold;
    u8 pad17;
    float adcAngle;
    u8 stickType;
    u8 stickShift;
    u8 stickMax;
    u8 stickMin;
    u8 triggerShift;
    u8 triggerMax;
    u8 triggerMin;
    u8 analogAB[3];
    u8 stickScale;
    u8 other[13];
};

extern "C" {
extern PadLibData HSD_PadLibData;
void HSD_PadInit(u8 count, PadSample* queue, u16 rumbleCount, RumbleEntry* entries);
void HSD_PadRenewStatus();
}

#endif
