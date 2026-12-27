#include "sdk/ai.h"
#include "sdk/audio.h"
#include "sdk/musyx.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string_view>

namespace {
void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}

void unexpectedDma() { check(false, "The silent device requested audio samples"); }

void checkDeviceWorker() {
    check(SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE),
          "Cannot isolate the dummy audio device");
    awl::musyx::configure(awl::musyx::Output::Device);
    check(!sndInit(64, 48, 16, 1, 0, 0xa00000) &&
              awl::musyx::stats().output == awl::musyx::Output::Device,
          "Cannot start the dummy audio device");
    awl::musyx::pause(true);
    alignas(32) u8 silence[4096]{};
    constexpr u32 samples = sizeof(silence) * 14 / 8;
    u32 played{};
    const auto refill = [](void*, u32 first, void*, u32 second, uaddr user) {
        *reinterpret_cast<u32*>(user) += first + second;
        return first + second;
    };
    const auto id = sndStreamAllocEx(255, silence, samples, 32000, 127, 64, 0, 0, 0, 0,
                                     0x30001, refill, reinterpret_cast<uaddr>(&played), nullptr);
    check(id != awl::musyx::invalidId, "Cannot allocate the silent test stream");
    sndStreamARAMUpdate(id, 0, samples, 0, 0);
    check(sndStreamActivate(id), "Cannot start the silent test stream");
    for (int i = 0; i < 2; ++i) {
        awl::musyx::pump();
        const auto before = played;
        SDL_Delay(60);
        awl::musyx::pump();
        check(played == before, "The paused worker advanced the test stream");
        awl::musyx::pause(false);
        // Require more than the initial 40 ms queue to exercise device refills.
        const auto deadline = SDL_GetTicks() + 2000;
        while (played - before < 3200 && SDL_GetTicks() < deadline) {
            SDL_Delay(5);
            awl::musyx::pump();
        }
        check(played - before >= 3200, "The resumed worker stopped feeding the audio device");
        awl::musyx::pause(true);
    }
    sndQuit();
    check(!awl::musyx::stats().initialized, "The paused device did not shut down");
}

void checkStreamLevels() {
    constexpr std::array<s16, 4> input{12000, -8000, -16000, 20000};
    std::array<s16, 4> result{};
    awl::audio::movie(input, 32000);
    awl::audio::disc(input, 32000);
    awl::audio::pause(true);
    check(!awl::audio::readMovie(result) && !awl::audio::readDisc(result),
          "Pausing consumed queued movie or disc samples");
    awl::audio::setLevels(50, 50, 0);
    awl::audio::pause(false);
    for (const auto read : {awl::audio::readMovie, awl::audio::readDisc}) {
        check(read(result) == 2, "Resuming lost queued stereo samples");
        for (std::size_t i = 0; i < result.size(); ++i)
            check(std::abs(result[i] - input[i] / 4) <= 1, "The stream ignored live master or music gain");
    }
    awl::audio::setLevels(-1, 100, 100);
    awl::audio::movie(input, 32000);
    check(awl::audio::readMovie(result) == 2 && result == std::array<s16, 4>{},
          "Muting the master left movie samples audible");
    awl::audio::setLevels(100, 0, 100);
    awl::audio::disc(input, 32000);
    check(awl::audio::readDisc(result) == 2 && result == std::array<s16, 4>{},
          "Muting music left disc samples audible");
    awl::audio::setLevels(100, 100, 100);
    awl::audio::stopMovie();
    awl::audio::stopDisc();
}

void checkDeviceDrift() {
    // Feed 10 ms packets to a slow and a fast device. A queue reset would
    // skip many steps of the ramp in one tick.
    std::array<s16, 2 * 320> input;
    std::array<s16, 2 * 324> output;
    for (int pairs : {310, 324}) {
        int previous = 0;
        for (int tick = 1; tick <= 1500; ++tick) {
            input.fill(tick * 8);
            awl::audio::disc(input, 32000);
            if (tick <= 3) continue; // Start with 30 ms in reserve.
            check(awl::audio::readDisc(std::span(output).first(2 * pairs)) == pairs,
                  "Clock drift exhausted the audio queue");
            check(std::abs(output[0] - previous) < 24, "Clock drift skipped part of the audio");
            previous = output[0];
        }
        check(previous > (1500 - 15) * 8, "Clock drift left the output more than 150 ms behind");
        awl::audio::stopDisc();
    }
}

void* unexpectedUpload(u32, u32) {
    check(false, "An empty sequence group requested samples");
    return nullptr;
}

void checkSequences() {
    // One setup, with empty program pages, reference lists and sample directory.
    std::array<u8, 136> project{};
    project[3] = 132;
    project[5] = 2;
    for (int i = 11; i <= 27; i += 4) project[i] = 40;
    project[31] = project[35] = 42;
    project[39] = 48;
    project[40] = project[41] = project[46] = 0xff;
    project[49] = 7;
    std::fill(project.end() - 4, project.end(), 0xff);
    u8 directory[]{0xff, 0xff};
    u8 pool[16]{};
    sndSetSampleDataUploadCallback(unexpectedUpload, 4096);
    check(sndPushGroup(project.data(), 2, nullptr, directory, pool, project.size(), sizeof(directory),
                       sizeof(pool)), "Could not push an empty sequence group");
    sndSetSampleDataUploadCallback(nullptr, 0);

    // One empty pattern followed by a track end. No notes or sample data.
    std::array<u8, 388> data{};
    const auto put = [&](int offset, u16 value) {
        data[offset] = value >> 8;
        data[offset + 1] = value;
    };
    put(2, 24);
    put(6, 344);
    put(10, 280);
    put(18, 120);
    put(26, 348);
    put(346, 372);
    put(350, 48);
    put(352, 0xffff);
    put(362, 96);
    put(368, 0xffff);
    put(374, 8);
    put(386, 0xffff);
    check(sndSeqPlayEx(2, 7, data.data(), nullptr, 0, data.size() - 1) == awl::musyx::invalidId,
          "A truncated arrangement reached the sequencer");
    check(sndSeqPlayEx(2, 9, data.data(), nullptr, 0, data.size()) == awl::musyx::invalidId,
          "A missing setup created a sequence handle");
    const auto play = [&] { return sndSeqPlayEx(2, 7, data.data(), nullptr, 0, data.size()); };
    const auto advance = [] {
        std::array<s16, 320> silence{};
        for (int i = 0; i < 100; ++i) {
            check(awl::musyx::render(silence) &&
                      std::all_of(silence.begin(), silence.end(), [](s16 sample) { return sample == 0; }),
                  "The empty sequence did not render silence");
        }
    };
    const auto once = play();
    check(sndSeqGetValid(once), "Could not start an empty sequence");
    sndSeqPause(once);
    advance();
    check(sndSeqGetValid(once), "A paused sequence expired");
    sndSeqContinue(once);
    sndSeqSpeed(once, 0);
    advance();
    check(sndSeqGetValid(once), "A zero-speed sequence advanced");
    sndSeqSpeed(once, 0x100);
    advance();
    check(!sndSeqGetValid(once), "A finished sequence kept its handle");

    put(368, 0xfffe); // Jump back to track entry zero.
    const auto fading = play();
    sndSeqVolume(0, 100, fading, 1);
    check(sndSeqGetValid(fading), "A stop fade released its handle immediately");
    advance();
    check(!sndSeqGetValid(fading), "A stop fade left the loop running");
    const auto stopped = play();
    sndSeqStop(stopped);
    check(stopped != awl::musyx::invalidId && !sndSeqGetValid(stopped), "Immediate stop failed");
    const auto loop = play();
    data.fill(0);
    sndSeqSpeed(stopped, 0);
    sndSeqContinue(stopped);
    sndSeqStop(stopped);
    advance();
    check(sndSeqGetValid(loop), "A loop lost its private copy of the arrangement");
    sndSeqPause(loop);
    check(sndPopGroup() && !sndSeqGetValid(loop), "Popping a sequence group left a paused handle");
}

void checkReverb() {
    HighQualityReverb effect{};
    effect.time = 1.5f;
    effect.coloration = effect.damping = 0.5f;
    effect.mix = 0.8f;
    check(sndAuxCallbackPrepareReverbHI(&effect), "Could not prepare the high-quality reverb");
    std::array<s32, 160> left{}, right{}, surround{};
    SND_AUX_INFO buffers{left, right, surround};
    left[0] = 24000;
    sndAuxCallbackReverbHI(0, &buffers, &effect);
    check(left[0] > 0 && left[0] < 24000 && !right[0] && !surround[0],
          "Reverb did not preserve the dry component of a left-channel impulse");
    sndSetAuxProcessingCallbacks(0, sndAuxCallbackReverbHI, &effect, 0xff, 0, nullptr, nullptr, 0xff, 0);
    std::array<s16, 320> pcm{};
    bool tail = false;
    for (int tick = 0; tick < 24; ++tick) {
        check(awl::musyx::render(pcm), "Could not advance the auxiliary bus");
        for (std::size_t i = 0; i < pcm.size(); i += 2) {
            tail |= pcm[i] != 0;
            check(!pcm[i + 1], "Reverb crossed channels with crosstalk disabled");
        }
    }
    check(tail, "The mixer dropped the reverb tail");
    effect.preDelay = std::numeric_limits<f32>::quiet_NaN();
    check(!sndAuxCallbackPrepareReverbHI(&effect), "Reverb accepted a non-finite delay");
    effect.preDelay = 0.01f;
    effect.crosstalk = 1;
    check(sndAuxCallbackPrepareReverbHI(&effect), "Could not replace a live reverb");
    check(awl::musyx::render(pcm) && std::all_of(pcm.begin(), pcm.end(), [](s16 v) { return !v; }),
          "Replacing reverb preserved the previous delay lines");
    left[0] = 24000;
    sndAuxCallbackReverbHI(0, &buffers, &effect);
    check(left[0] && left[0] == right[0], "Full crosstalk did not share the impulse");
    sndSetAuxProcessingCallbacks(0, nullptr, nullptr, 0xff, 0, nullptr, nullptr, 0xff, 0);
    for (int tick = 0; tick < 24; ++tick) {
        check(awl::musyx::render(pcm) && std::all_of(pcm.begin(), pcm.end(), [](s16 v) { return !v; }),
              "A detached reverb reached the mixer");
    }
}
} // namespace

int main() {
    AIInit(nullptr);
    int buffer{};
    AIInitDMA(&buffer, sizeof(buffer));
    check(AIGetDMAStartAddr() == reinterpret_cast<uaddr>(&buffer), "DMA address was truncated");
    check(!AIRegisterDMACallback(unexpectedDma), "New device had an existing DMA callback");
    AIStartDMA();
    check(AIRegisterDMACallback(nullptr) == unexpectedDma, "DMA callback replacement failed");
    AISetStreamSampleRate(1);
    AISetStreamVolLeft(101);
    AISetStreamVolRight(99);
    AISetStreamPlayState(1);
    AISetStreamPlayState(0);
    const auto ai = awl::ai::stats();
    check(ai.sampleRate == 1 && ai.streamStarts == 1 && ai.dmaStarts == 1 && !ai.playState,
          "Silent stream register state is incorrect");
    check(AIGetStreamVolLeft() == 101 && AIGetStreamVolRight() == 99, "Lost a stereo level");

    check(!sndInit(64, 48, 16, 1, 0, 0xa00000), "Sound initialization failed");
    sndMasterVolume(80, 0, 1, 0);
    sndMasterVolume(60, 0, 0, 1);
    check(sndPushGroup(&buffer, 2, nullptr, &buffer, &buffer, sizeof(buffer), sizeof(buffer),
                       sizeof(buffer)) && sndPopGroup() && !sndPopGroup(),
          "Group tracking underflowed");
    check(sndFXStartEx(1, 127, 64, 0) == awl::musyx::invalidId &&
          sndFXCheck(0) == awl::musyx::invalidId, "Unavailable effect created a live voice");
    check(sndSeqPlayEx(0, 0, nullptr, nullptr, 0, 0) == awl::musyx::invalidId && !sndSeqGetValid(0),
          "Unavailable sequence created a live voice");
    const auto state = awl::musyx::stats();
    check(state.musicVolume == 80 && state.effectsVolume == 60 && state.unavailable == 2 &&
          state.firstUnavailable && std::string_view(state.firstUnavailable) == "sndFXStartEx",
          "Unsupported audio services were not accounted for");
    sndQuit();
    check(!awl::musyx::stats().initialized, "Sound device stayed active after shutdown");

    awl::musyx::configure(awl::musyx::Output::Offline);
    check(!sndInit(64, 48, 16, 1, 0, 0xa00000) &&
              awl::musyx::stats().output == awl::musyx::Output::Offline,
          "Cannot reinitialize the sound device with the offline mixer");
    check(!sndPushGroup(&buffer, 2, nullptr, &buffer, &buffer, sizeof(buffer), sizeof(buffer),
                        sizeof(buffer)) && !sndPopGroup(),
          "The offline mixer accepted a truncated group or left an entry on the stack");
    s16 partialFrame[]{123};
    check(!awl::musyx::render(partialFrame) && partialFrame[0] == 123,
          "The mixer wrote a partial stereo frame");
    checkSequences();
    checkReverb();
    checkStreamLevels();
    checkDeviceDrift();
    sndQuit();
    checkDeviceWorker();
}
