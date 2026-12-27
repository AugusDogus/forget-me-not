#ifndef GAME_SOUND_STREAM_H
#define GAME_SOUND_STREAM_H

#include "dolphin/types.h"

struct DspHeader {
    u32 samples;
    u32 nibbles;
    u32 rate;
    u16 loop;
    u16 format;
    u32 loopStart;
    u32 loopEnd;
    u32 current;
    s16 coefficients[8][2];
    u16 gain;
    u16 predictor;
    s16 hist1;
    s16 hist2;
    u16 loopPredictor;
    s16 loopHist1;
    s16 loopHist2;
    u8 pan;
    u8 reserved[21];
};

// The group constructor and the mono player use two names for the same
// 96-byte record. The final 22 bytes are channel metadata, not DSP words.
struct StreamInfo : DspHeader {};

struct StreamHeader {
    u8 data[6];
    s16 count;
    u32 blockSize;
    u8 reserved[52];
    StreamInfo tracks[];
};

#endif
