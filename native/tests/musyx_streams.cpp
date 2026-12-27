#include "disc.h"
#include "game/DvdErrorScreen.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "game/SoundPlayback.h"
#include "game/Task.h"
#include "sdk/audio.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/musyx.h"
#include "sdk/vi.h"

#include <algorithm>
#include <array>
#include <cassert>

extern "C" {
bool LoadStreamHeaderArchive(SoundManager*);
s32 PlaySoundStream(SoundManager*, s32, s32, u32*, void**);
void* FindStreamGroupById(SoundControl*, u32);
bool AreAllStreamChannelsNonIdle(void*);
bool StopStreamChannels(void*);
}

namespace {
using awl::musyx::invalidId;

void update(TaskManager* tasks) {
    awl::vi::retrace();
    tasks->BeginUpdate(0);
    tasks->UpdateQueue::Update(0);
    tasks->UpdateQueue::Clear();
}

struct Refill {
    alignas(32) u8 buffer[0x8000]{};
    unsigned calls{}, played{};
    bool wrapped{};
};
constexpr u32 samples = sizeof(Refill::buffer) * 14 / 8;
u32 refill(void* first, u32 size, void* second, u32 extra, uaddr token) {
    auto& state = *reinterpret_cast<Refill*>(token);
    const auto offset = state.played % samples;
    assert(first == state.buffer + (offset / 14) * 8);
    assert(size && size <= samples - offset);
    if (extra) {
        assert(second == state.buffer && offset + size == samples);
        state.wrapped = true;
    }
    // Leave one partial update for the game thread to retry.
    const u32 consumed = state.calls++ == 0 ? 14 : size + extra;
    state.played += consumed;
    return consumed;
}

void streamBuffer() {
    Refill state;
    const auto id = sndStreamAllocEx(255, state.buffer, samples, 48000, 127, 64, 0, 0, 0, 0,
                                     0x30001, refill, reinterpret_cast<uaddr>(&state), nullptr);
    assert(id != invalidId);
    s16 coefficients[8][2]{};
    sndStreamADPCMParameter(id, coefficients);
    sndStreamARAMUpdate(id, 0, samples, 0, 0);
    sndStreamMixParameterEx(id, 110, 64, 0, 0, 0);
    sndStreamFrq(id, 48000);
    assert(sndStreamActivate(id));
    std::array<s16, 320> block;
    for (int i = 0; i < 300; ++i) {
        const auto calls = state.calls;
        assert(awl::musyx::render(block));
        assert(state.calls == calls);
        assert(std::all_of(block.begin(), block.end(), [](s16 sample) { return sample == 0; }));
        awl::vi::retrace();
    }
    assert(state.played > samples && state.wrapped);
    // A constant ADPCM signal on the same live stream, no predictor history.
    for (unsigned i = 0; i < sizeof(state.buffer); i += 8) {
        state.buffer[i] = 11;
        std::fill_n(state.buffer + i + 1, 7, 0x11);
    }
    sndStreamARAMUpdate(id, 0, samples, 0, 0);
    awl::audio::setLevels(100, 100, 0);
    for (int i = 0; i < 5; ++i) assert(awl::musyx::render(block));
    assert(std::all_of(block.begin(), block.end(), [](s16 sample) { return sample > 0; }));
    // AWL's stereo IDSP headers use 0 for left and 128 for right.
    sndStreamMixParameterEx(id, 110, 128, 0, 0, 0);
    for (int i = 0; i < 2; ++i) assert(awl::musyx::render(block));
    for (std::size_t i = 0; i < block.size(); i += 2) {
        assert(block[i] == 0 && block[i + 1] > 0);
    }
    awl::audio::setLevels(100, 0, 100);
    assert(awl::musyx::render(block));
    assert(std::all_of(block.begin(), block.end(), [](s16 sample) { return sample == 0; }));
    awl::audio::setLevels(100, 100, 100);
    sndStreamDeactivate(id);
    const auto calls = state.calls;
    awl::vi::retrace();
    assert(state.calls == calls);
    sndStreamFree(id);
    assert(!sndStreamActivate(id));
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    FileManager files;
    auto* tasks = new ("test", 1) TaskManager;
    awl::musyx::configure(awl::musyx::Output::Offline);
    auto* sound = AwlCreateSoundManager("test", 2);
    assert(awl::musyx::stats().output == awl::musyx::Output::Offline);
    streamBuffer();

    assert(LoadStreamHeaderArchive(sound));
    // Exercise both sides of the DVD callback and group recycling. Never
    // submit any of the retail stream data to the offline renderer.
    u32 rejected{};
    assert(PlaySoundStream(sound, -1, 0x8000, &rejected, nullptr) == -1 && rejected == invalidId);
    assert(PlaySoundStream(sound, 6, 0x8000, &rejected, nullptr) == -1 && rejected == invalidId);
    assert(PlaySoundStream(sound, 0, 2048, &rejected, nullptr) == -1 && rejected == invalidId);
    for (int i = 0; i < 12; ++i) {
        u32 handle{};
        const auto id = PlaySoundStream(sound, i / 2, 0x8000, &handle, nullptr);
        assert(id != -1 && handle == u32(id));
        auto* group = FindStreamGroupById(sound->voices, handle);
        assert(group && AreAllStreamChannelsNonIdle(group));
        if (i % 2) {
            update(tasks);
            update(tasks);
            assert(FindStreamGroupById(sound->voices, handle) == group);
            assert(AreAllStreamChannelsNonIdle(group));
        }
        assert(StopStreamChannels(group) == bool(i % 2));
        update(tasks);
        assert(handle == invalidId && !FindStreamGroupById(sound->voices, id));
    }
    sndQuit();
}
