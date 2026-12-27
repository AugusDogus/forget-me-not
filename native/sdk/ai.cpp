#include "sdk/ai.h"

#include "sdk/audio.h"
#include "sdk/decoder.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {
awl::ai::Stats state;
uaddr dmaStart;
AIDmaCallback dmaCallback;

// The DVD drive advances through its first range once. A second prepare
// replaces the range to repeat at EOF without interrupting the first.
awl::Bytes remaining, repeat;
awl::Decoder decoder;
u32 phase;
constexpr u32 packetBytes = 32, packetSamples = 28;
constexpr u32 phasePerPacket = 60000 * packetSamples;
constexpr u32 maxPackets = (48000 * 1001 + phasePerPacket - 1) / phasePerPacket;

bool decode(u32 packets, u32 rate) {
    const u32 size = packets * packetBytes;
    const u32 samples = packets * packetSamples;
    if (!decoder.init(AV_CODEC_ID_ADPCM_DTK, 2, rate) || av_new_packet(decoder.packet, size) < 0)
        return false;
    std::memcpy(decoder.packet->data, remaining.data(), size);
    if (!decoder.receive()) return false;
    const auto& frame = *decoder.frame;
    const bool valid = frame.format == AV_SAMPLE_FMT_S16P && frame.nb_samples == int(samples) &&
                       frame.ch_layout.nb_channels == 2;
    if (valid) {
        std::array<s16, 2 * packetSamples * maxPackets> stereo;
        const auto* left = reinterpret_cast<const s16*>(frame.data[0]);
        const auto* right = reinterpret_cast<const s16*>(frame.data[1]);
        for (u32 i = 0; i < samples; ++i) {
            stereo[2 * i] = left[i] * state.left / 255;
            stereo[2 * i + 1] = right[i] * state.right / 255;
        }
        awl::audio::disc({stereo.data(), 2 * samples}, rate);
        state.discSamples += samples;
    }
    av_frame_unref(decoder.frame);
    return valid;
}
} // namespace

namespace awl::ai {
Stats stats() { return state; }

bool discActive() { return !remaining.empty(); }

void prepareDisc(Bytes range) {
    if (!discActive()) remaining = range;
    repeat = range;
}

void stopDisc() {
    remaining = repeat = {};
    phase = 0;
    avcodec_free_context(&decoder.context);
    audio::stopDisc();
}

void retrace() {
    if (!discActive() || !state.playState) return;
    // NTSC delivers 60000/1001 fields per second. Carry fractional packets
    // across retraces and across the gapless handoff to the repeat range.
    const u32 rate = state.sampleRate ? 48000 : 32000;
    phase += rate * 1001;
    u32 packets = phase / phasePerPacket;
    phase %= phasePerPacket;
    while (packets) {
        const auto count = std::min<u32>(packets, remaining.size() / packetBytes);
        if (!count || !decode(count, rate)) {
            std::fputs("hmawl: DVD audio decoding failed. Check the disc image and FFmpeg DTK support.\n",
                       stderr);
            stopDisc();
            return;
        }
        packets -= count;
        remaining = remaining.subspan(count * packetBytes);
        if (remaining.empty()) {
            remaining = repeat;
            avcodec_flush_buffers(decoder.context);
            ++state.discLoops;
        }
    }
}
} // namespace awl::ai

extern "C" {

void AIInit(void*) {
    awl::ai::stopDisc();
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

// The native mixer supplies its own output, independent of console DMA.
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
    else awl::audio::stopDisc();
}

u8 AIGetStreamVolLeft() { ++state.calls; return state.left; }
u8 AIGetStreamVolRight() { ++state.calls; return state.right; }
void AISetStreamVolLeft(u8 value) { ++state.calls; state.left = value; }
void AISetStreamVolRight(u8 value) { ++state.calls; state.right = value; }

} // extern "C"
