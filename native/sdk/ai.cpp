#include "sdk/ai.h"

#include <utility>

namespace {
awl::ai::Stats state;
uaddr dmaStart;
AIDmaCallback dmaCallback;
} // namespace

awl::ai::Stats awl::ai::stats() { return state; }

extern "C" {

void AIInit(void*) {
    state = {};
    ++state.calls;
    dmaStart = 0;
    dmaCallback = nullptr;
}

void AIInitDMA(void* buffer, u32 bytes) {
    ++state.calls;
    dmaStart = reinterpret_cast<uaddr>(buffer);
    state.dmaBytes = bytes;
}

uaddr AIGetDMAStartAddr() {
    ++state.calls;
    return dmaStart;
}

// The silent backend tracks register writes. It never submits PCM buffers
// or calls a mixer to fill a new DMA block.
void AIStartDMA() {
    ++state.calls;
    ++state.dmaStarts;
}

AIDmaCallback AIRegisterDMACallback(AIDmaCallback callback) {
    ++state.calls;
    return std::exchange(dmaCallback, callback);
}

void AISetStreamSampleRate(u32 rate) {
    ++state.calls;
    state.sampleRate = rate;
}

void AISetStreamPlayState(u32 playing) {
    ++state.calls;
    state.playState = playing;
    if (playing) ++state.streamStarts;
}

u8 AIGetStreamVolLeft() { ++state.calls; return state.left; }
u8 AIGetStreamVolRight() { ++state.calls; return state.right; }
void AISetStreamVolLeft(u8 value) { ++state.calls; state.left = value; }
void AISetStreamVolRight(u8 value) { ++state.calls; state.right = value; }

} // extern "C"
