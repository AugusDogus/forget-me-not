#pragma once

#include "dolphin/types.h"

namespace awl::ai {

struct Stats {
    u64 calls{}, dmaStarts{}, streamStarts{};
    u32 dmaBytes{}, sampleRate{}, playState{};
    u8 left{}, right{};
};

Stats stats();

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
