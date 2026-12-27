#pragma once

#include "bytes.h"
#include "dolphin/types.h"

namespace awl::ai {

struct Stats {
    u64 calls{}, dmaStarts{}, streamStarts{};
    u64 discSamples{}, discLoops{};
    u32 dmaBytes{}, sampleRate{}, playState{};
    u8 left{}, right{};
};

Stats stats();
// The drive validates the range and keeps its memory mapped until stopDisc().
void prepareDisc(Bytes range);
bool discActive();
void retrace();
void stopDisc();

} // namespace awl::ai

using AIDmaCallback = void (*)();

extern "C" {
void AIInit(void* stack);
void AIInitDMA(void* buffer, u32 bytes);
uaddr AIGetDMAStartAddr();
void AIStartDMA();
AIDmaCallback AIRegisterDMACallback(AIDmaCallback callback);
void AISetStreamSampleRate(u32 rate);
void AISetStreamPlayState(u32 state);
u8 AIGetStreamVolLeft();
u8 AIGetStreamVolRight();
void AISetStreamVolLeft(u8 level);
void AISetStreamVolRight(u8 level);
}
