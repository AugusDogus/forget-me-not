#include "sdk/musyx.h"

#include "sdk/ai.h"
#include "sdk/audio.h"
#include "sdk/os.h"

#include <SDL3/SDL_error.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <optional>
#include <unordered_map>

// MusyX's native s64/u64 typedefs differ from the game's on LP64.
namespace pc {
#include "musyx_pc.inc"
#include <musyx/hardware.h>
#include <musyx/stream.h>
} // namespace pc

namespace {
using namespace awl::musyx;
Stats state;
Output requested;
std::array<u16, 128> groups;
SndUploadCallback upload;

// Scripts wait for handles even when headless or without an audio device.
struct Cue {
    u32 id = invalidId;
    u16 group{};
    std::optional<OSTime> stop;
};
std::array<Cue, SND_MAX_SEQINSTANCES> cues;
u32 nextCue;

// The PC mixer accepts a 32-bit token. Keep the game pointer and all DVD
// work on the game thread. The mixer only publishes a count of samples.
struct Stream {
    u32 id = invalidId;
    u8* buffer{};
    u32 samples{}, offset{};
    SndRefillCallback refill{};
    uaddr user{};
    bool playing{};
};
std::array<Stream, STREAM_MAX_SLOTS> streams;
std::array<std::atomic<u32>, STREAM_MAX_SLOTS> pending;

u32 played(void*, u32 first, void*, u32 second, u32 slot) {
    pending[slot].fetch_add(first + second, std::memory_order_relaxed);
    return first + second;
}

auto streamSlot(u32 id) {
    return std::find_if(streams.begin(), streams.end(), [id](const Stream& stream) { return stream.id == id; });
}

// Stereo IDSP pairs use 0 and 128. MusyX's stereo allocator stops at
// 127 because the hardware panner treats 128 as a surround send.
u8 streamPan(u8 pan) { return std::min<u8>(pan, 127); }

Cue* findCue(u32 id) {
    for (auto& cue : cues) {
        if (cue.stop && *cue.stop <= awl::os::now()) cue = {};
        if (cue.id == id) return &cue;
    }
    return nullptr;
}

// The 32-bit game's listener buffer cannot hold the native linked-list pointers.
std::unordered_map<void*, pc::SND_LISTENER> listeners;

// The console's work area is too small for native delay-line pointers. The
// mixer receives only stable, independently owned PC objects, never game RAM.
static_assert(sizeof(HighQualityReverb) == 0x1e0);
std::unordered_map<void*, pc::SND_AUX_REVERBHI> reverbs;

pc::SND_AUX_REVERBHI* findReverb(void* key) {
    const auto it = reverbs.find(key);
    return it == reverbs.end() ? nullptr : &it->second;
}

bool active() { return state.output != Output::Silent; }

u32 unavailable(const char* operation) {
    ++state.calls;
    if (!state.unavailable++) state.firstUnavailable = operation;
    return invalidId;
}

void initOutput(u8 voices, u8 music, u8 effects, u8 studios, u32 flags, u32 bytes) {
    if (requested == Output::Silent) return;
    const pc::SND_PC_CONFIG config{32000, 2};
    if (!pc::sndPCConfigure(&config) || pc::sndPCInit(voices, music, effects, studios, flags, bytes)) {
        std::fputs("hmawl: MusyX initialization failed. Continuing without game audio.\n", stderr);
        return;
    }
    if (requested == Output::Device && !pc::sndPCStartAudio()) {
        std::fprintf(stderr, "hmawl: Cannot open audio output (%s). Continuing without game audio.\n",
                     SDL_GetError());
        pc::sndPCQuit();
        return;
    }
    state.output = requested;
    if (state.paused && requested == Output::Device) pc::sndPCPauseAudio(true);
}

// The SDK's validity lookup is unlocked. Speed and resume assume a live
// instance, so the render thread must not retire it between lookup and use.
bool withSequence(u32 id, auto action) {
    if (id & SND_SEQ_CROSSFADE_ID) return false;
    pc::hwIRQEnterCritical();
    const bool valid = pc::sndPCSeqGetValid(id);
    if (valid) action();
    pc::hwIRQLeaveCritical();
    return valid;
}

// The sequencer indexes its track and volume tables directly. The game
// supplies the assignments on the stack, including script-selected groups.
bool validParameters(const pc::SND_PLAYPARA& params) {
    if (params.flags & SND_PLAYPARA_SEQVOLDEF) {
        if (params.numSeqVolDef > 64 || (params.numSeqVolDef && !params.seqVolDef)) return false;
        for (u32 i = 0; i < params.numSeqVolDef; ++i) {
            const auto& assignment = params.seqVolDef[i];
            if (assignment.track >= 64 || assignment.volGroup > SND_MAX_USER_VOLGROUP) return false;
        }
    }
    if (params.flags & SND_PLAYPARA_VOLUME) {
        if (params.numFaded && !params.faded) return false;
        for (u32 i = 0; i < params.numFaded; ++i)
            if (params.faded[i] > SND_MAX_USER_VOLGROUP) return false;
    }
    return true;
}
} // namespace

awl::musyx::Stats awl::musyx::stats() { return state; }
void awl::musyx::configure(Output output) { requested = output; }

void awl::musyx::setLevels(int master, int music, int effects) {
    pc::sndPCSetMixLevels(master, music, effects);
}

void awl::musyx::pause(bool value) {
    state.paused = value;
    if (state.output == Output::Device) pc::sndPCPauseAudio(value);
}

bool awl::musyx::render(std::span<s16> stereo) {
    if (state.output != Output::Offline || stereo.size() % 2) return false;
    if (state.paused) {
        std::fill(stereo.begin(), stereo.end(), 0);
        return true;
    }
    return pc::sndPCRender(stereo.data(), stereo.size() / 2);
}

void awl::musyx::pump() {
    if (!active()) return;
    for (size_t i = 0; i < streams.size(); ++i) {
        auto& stream = streams[i];
        if (!stream.playing) continue;
        const auto available = std::min(stream.samples, pending[i].load(std::memory_order_relaxed));
        if (!available) continue;
        const auto first = std::min(available, stream.samples - stream.offset);
        const auto bytes = stream.offset / SND_STREAM_ADPCM_BLKSIZE * SND_STREAM_ADPCM_BLKBYTES;
        const auto id = stream.id;
        // Consume before dispatch. The callback can stop the channel or
        // request only the portion up to the next interleaved block.
        pending[i].fetch_sub(available, std::memory_order_relaxed);
        const auto consumed = stream.refill(stream.buffer + bytes, first, first < available ? stream.buffer : nullptr,
                                            available - first, stream.user);
        if (stream.id != id || !stream.playing) continue;
        const auto used = std::min(consumed, available);
        stream.offset = (stream.offset + used) % stream.samples;
        if (used < available) pending[i].fetch_add(available - used, std::memory_order_relaxed);
    }
}

extern "C" {

// The renderer uses its own allocator. Game arena allocations belong to the
// main thread and must never be accessed from the SDL audio thread.
void sndSetHooks(SoundHooks*) { ++state.calls; }

s32 sndInit(u8 voices, u8 music, u8 effects, u8 studios, u32 flags, u32 bytes) {
    ++state.calls;
    if (!voices || !studios || state.initialized) return -1;
    initOutput(voices, music, effects, studios, flags, bytes);
    state.initialized = true;
    state.aramBytes = bytes;
    return 0;
}

void sndQuit() {
    ++state.calls;
    awl::audio::stopMovie();
    awl::ai::stopDisc();
    if (active()) pc::sndPCQuit();
    streams.fill({});
    for (auto& count : pending) count.store(0, std::memory_order_relaxed);
    state.output = Output::Silent;
    state.initialized = false;
    state.groups = 0;
    cues.fill({});
    nextCue = 0;
    upload = nullptr;
    listeners.clear();
    for (auto& [key, effect] : reverbs) pc::sndAuxCallbackShutdownReverbHI(&effect);
    reverbs.clear();
}

void sndSilence() {
    ++state.calls;
    cues.fill({});
    if (active()) pc::sndPCSilence();
}

void sndOutputMode(s32 mode) {
    ++state.calls;
    if (mode < pc::SND_OUTPUTMODE_MONO || mode > pc::SND_OUTPUTMODE_SURROUND) return;
    state.outputMode = mode;
    if (active()) {
        pc::hwIRQEnterCritical();
        pc::sndPCOutputMode(static_cast<pc::SND_OUTPUTMODE>(mode));
        pc::hwIRQLeaveCritical();
    }
}

void sndVolume(u8 volume, u16 duration, u8 group) {
    ++state.calls;
    ++state.volumeChanges;
    if (active()) pc::sndPCVolume(volume, duration, group);
}

void sndMasterVolume(u8 volume, u16 duration, u8 music, u8 effects) {
    ++state.calls;
    ++state.volumeChanges;
    if (music) state.musicVolume = volume;
    if (effects) state.effectsVolume = volume;
    if (active()) pc::sndPCMasterVolume(volume, duration, music, effects);
}

void sndFXAssignVolGroup2FXId(u16 effect, u8 group) {
    ++state.calls;
    ++state.groupAssignments;
    if (active()) pc::sndPCFXAssignVolGroup2FXId(effect, group);
}

void sndSetSampleDataUploadCallback(SndUploadCallback callback, u32 chunkSize) {
    ++state.calls;
    upload = callback;
    if (active()) pc::sndPCSetSampleDataUploadCallback(callback, chunkSize);
}

bool sndPushGroup(void* project, u16 id, void* samples, void* directory, void* pool,
                  u32 projectSize, u32 directorySize, u32 poolSize) {
    ++state.calls;
    if (!state.initialized || !project || !directory || !pool || state.groups == groups.size())
        return false;
    if (active()) {
        // Only the original game's bounded DVD callback supplies sample bytes.
        if (samples || !upload) return false;
        const pc::SND_PC_GROUP_ASSETS assets{{project, projectSize}, {pool, poolSize},
                                             {directory, directorySize}, {nullptr, SIZE_MAX}};
        pc::SND_PC_ASSET_ERROR error{};
        if (!pc::sndPCValidateGroup(&assets, &error)) {
            std::fprintf(stderr, "hmawl: Cannot load sound group %u (%s offset %zu, %s). Check the disc image.\n",
                         id, error.section, error.offset, error.reason);
            return false;
        }
        if (!pc::sndPCPushGroup(project, id, nullptr, directory, pool)) return false;
    }
    groups[state.groups++] = id;
    return true;
}

bool sndPopGroup() {
    ++state.calls;
    if (!state.groups) return false;
    const auto group = groups[state.groups - 1];
    if (active() && !pc::sndPCPopGroup()) return false;
    for (auto& cue : cues)
        if (cue.group == group) cue = {};
    --state.groups;
    return true;
}

u8 sndAddListenerEx(void* listener, void* pos, void* dir, void* heading, void* up, f32 front,
                    f32 back, f32 speed, f32 offset, u32 flags, u8 volume, void* room) {
    ++state.calls;
    if (!state.initialized || !listener || room) return false;
    const auto [it, inserted] = listeners.try_emplace(listener);
    if (!inserted || !active()) return inserted;
    if (pos && dir && heading && up && pc::sndPCAddListenerEx(
            &it->second, static_cast<pc::SND_FVECTOR*>(pos), static_cast<pc::SND_FVECTOR*>(dir),
            static_cast<pc::SND_FVECTOR*>(heading), static_cast<pc::SND_FVECTOR*>(up),
            front, back, speed, offset, flags, volume, nullptr)) return true;
    listeners.erase(it);
    return false;
}

u8 sndUpdateListener(void* listener, void* pos, void* dir, void* heading, void* up, u8 volume,
                     void* room) {
    ++state.calls;
    ++state.listenerUpdates;
    const auto it = listeners.find(listener);
    if (it == listeners.end() || room) return false;
    return !active() || (pos && dir && heading && up && pc::sndPCUpdateListener(
        &it->second, static_cast<pc::SND_FVECTOR*>(pos), static_cast<pc::SND_FVECTOR*>(dir),
        static_cast<pc::SND_FVECTOR*>(heading), static_cast<pc::SND_FVECTOR*>(up), volume, nullptr));
}

u8 sndRemoveListener(void* listener) {
    ++state.calls;
    const auto it = listeners.find(listener);
    if (it == listeners.end() || (active() && !pc::sndPCRemoveListener(&it->second))) return false;
    listeners.erase(it);
    return true;
}

u32 sndAddEmitterEx(void* emitter, void* pos, void* dir, f32 distance, f32 compression,
                    u32 flags, u16 effect, u16 group, u8 maximum, u8 minimum, void* room) {
    ++state.effects;
    // AWL requests one-shot emitters without persistent storage or a room.
    if (!active() || emitter || room || flags || !pos || !dir || !(distance > 0))
        return unavailable(__func__);
    ++state.calls;
    return pc::sndPCAddEmitterEx(nullptr, static_cast<pc::SND_FVECTOR*>(pos),
        static_cast<pc::SND_FVECTOR*>(dir), distance, compression, flags, effect, group,
        maximum, minimum, nullptr);
}

u32 sndFXStartEx(u16 effect, u8 volume, u8 pan, u8 studio) {
    ++state.effects;
    if (!active() || studio != 0) return unavailable(__func__);
    ++state.calls;
    return pc::sndPCFXStartEx(effect, volume, pan, studio);
}

u32 sndFXCheck(u32 id) {
    ++state.calls;
    if (!active()) return invalidId;
    // The 2.0.0 SDK leaves the voice lookup unlocked.
    pc::hwIRQEnterCritical();
    const auto result = pc::sndPCFXCheck(id);
    pc::hwIRQLeaveCritical();
    return result;
}

u8 sndFXKeyOff(u32 id) {
    ++state.calls;
    return active() && pc::sndPCFXKeyOff(id);
}

u8 sndFXCtrl(u32 id, u8 ctrl, u8 value) {
    ++state.calls;
    return active() && pc::sndPCFXCtrl(id, ctrl, value);
}

u32 sndSeqPlayEx(u16 group, u16 song, void* data, void* parameters, u8 studio, u32 bytes) {
    ++state.sequences;
    const auto end = groups.begin() + state.groups;
    if (!data || studio || std::find(groups.begin(), end, group) == end)
        return unavailable(__func__);
    if (active()) {
        auto* params = static_cast<pc::SND_PLAYPARA*>(parameters);
        if (params && !validParameters(*params)) return unavailable(__func__);
        pc::SND_PC_ASSET_ERROR error{};
        if (!pc::sndPCValidateArrangement({data, bytes}, &error)) {
            std::fprintf(stderr, "hmawl: Cannot play sequence %u in group %u (offset %zu, %s). Check the disc image.\n",
                         song, group, error.offset, error.reason);
            return unavailable(__func__);
        }
        ++state.calls;
        return pc::sndPCSeqPlayEx(group, song, data, params, studio);
    }
    auto* cue = findCue(invalidId);
    if (!cue) return unavailable(__func__);
    ++state.calls;
    // Match MusyX's public ID allocation, reserving bit 31 for crossfades.
    while (findCue(nextCue)) nextCue = (nextCue + 1) & ~SND_SEQ_CROSSFADE_ID;
    *cue = {nextCue, group, {}};
    nextCue = (nextCue + 1) & ~SND_SEQ_CROSSFADE_ID;
    return cue->id;
}

u8 sndSeqGetValid(u32 id) {
    ++state.calls;
    if (active()) return withSequence(id, [] {});
    return id != invalidId && findCue(id);
}
void sndSeqStop(u32 id) {
    ++state.calls;
    if (active()) pc::sndPCSeqStop(id);
    else if (auto* cue = findCue(id)) *cue = {};
}
void sndSeqPause(u32 id) {
    ++state.calls;
    if (active()) pc::sndPCSeqPause(id);
}
void sndSeqContinue(u32 id) {
    ++state.calls;
    if (active()) withSequence(id, [id] { pc::sndPCSeqContinue(id); });
}
void sndSeqSpeed(u32 id, u16 speed) {
    ++state.calls;
    if (active()) withSequence(id, [=] { pc::sndPCSeqSpeed(id, speed); });
}
void sndSeqVolume(u8 volume, u16 duration, u32 id, u8 mode) {
    ++state.calls;
    if (active()) {
        pc::sndPCSeqVolume(volume, duration, id, mode);
        return;
    }
    if (auto* cue = findCue(id); id != invalidId && cue) {
        if ((mode & SND_SEQVOL_MODEMASK) == SND_SEQVOL_STOP)
            cue->stop = awl::os::now() + OSTime(duration) * (__OSBusClock / 4000);
        else
            cue->stop.reset();
    }
}

u32 sndStreamAllocEx(u8 priority, void* buffer, u32 samples, u32 rate, u8 volume, u8 pan, u8 span, u8 auxA,
                     u8 auxB, u8 studio, u32 flags, SndRefillCallback refill, uaddr user, void* coefficients) {
    ++state.streams;
    if (!active()) return unavailable(__func__);
    ++state.calls;
    // AWL uses manually uploaded ADPCM, with one inactive voice per channel.
    if (flags != (SND_STREAM_MANUALARAMUPD | SND_STREAM_INACTIVE | SND_STREAM_ADPCM) ||
        !refill || samples % SND_STREAM_ADPCM_BLKSIZE) return invalidId;
    auto it = streamSlot(invalidId);
    if (it == streams.end()) return invalidId;
    const auto slot = static_cast<u32>(it - streams.begin());
    pc::SND_ADPCMSTREAM_INFO info{};
    if (coefficients) std::memcpy(&info, coefficients, sizeof(info));
    const auto id = pc::sndPCStreamAllocEx(priority, buffer, samples, rate, volume, streamPan(pan),
                                           span, auxA, auxB, studio, flags, played, slot, &info);
    if (id != invalidId) *it = {id, static_cast<u8*>(buffer), samples, 0, refill, user};
    return id;
}

void sndStreamFree(u32 id) {
    ++state.calls;
    auto it = streamSlot(id);
    if (id == invalidId || it == streams.end()) return;
    pc::sndPCStreamFree(id);
    pending[it - streams.begin()].store(0, std::memory_order_relaxed);
    *it = {};
}
void sndStreamDeactivate(u32 id) {
    ++state.calls;
    auto it = streamSlot(id);
    if (id == invalidId || it == streams.end()) return;
    pc::sndPCStreamDeactivate(id);
    pending[it - streams.begin()].store(0, std::memory_order_relaxed);
    it->offset = 0;
    it->playing = false;
}
bool sndStreamActivate(u32 id) {
    ++state.calls;
    auto it = streamSlot(id);
    if (id == invalidId || it == streams.end() || !pc::sndPCStreamActivate(id)) return false;
    it->playing = true;
    return true;
}
void sndStreamMixParameterEx(u32 id, u8 volume, u8 pan, u8 span, u8 auxA, u8 auxB) {
    ++state.calls;
    if (active()) pc::sndPCStreamMixParameterEx(id, volume, streamPan(pan), span, auxA, auxB);
}
void sndStreamFrq(u32 id, u32 rate) {
    ++state.calls;
    if (active() && rate) pc::sndPCStreamFrq(id, rate);
}
void sndStreamADPCMParameter(u32 id, void* coefficients) {
    ++state.calls;
    if (!active() || !coefficients) return;
    pc::SND_ADPCMSTREAM_INFO info;
    std::memcpy(&info, coefficients, sizeof(info));
    pc::sndPCStreamADPCMParameter(id, &info);
}
void sndStreamARAMUpdate(u32 id, u32 offset, u32 count, u32 offset2, u32 count2) {
    ++state.calls;
    auto it = streamSlot(id);
    if (id == invalidId || it == streams.end() || offset > it->samples || count > it->samples - offset ||
        offset2 > it->samples || count2 > it->samples - offset2) return;
    pc::sndPCStreamARAMUpdate(id, offset, count, offset2, count2);
}

void sndSetAuxProcessingCallbacks(u8 studio, SndAuxCallback a, void* userA, u8 midiA, u32 seqA,
                                  SndAuxCallback b, void* userB, u8 midiB, u32 seqB) {
    ++state.calls;
    if (!active() || studio != 0) return;
    // AWL only prepares high-quality reverb, with MIDI control disabled.
    auto* busA = a == sndAuxCallbackReverbHI && midiA == SND_MIDI_NONE ? findReverb(userA) : nullptr;
    auto* busB = b == sndAuxCallbackReverbHI && midiB == SND_MIDI_NONE ? findReverb(userB) : nullptr;
    pc::sndPCSetAuxProcessingCallbacks(studio,
        busA ? pc::sndPCAuxCallbackReverbHI : nullptr, busA, midiA, seqA,
        busB ? pc::sndPCAuxCallbackReverbHI : nullptr, busB, midiB, seqB);
}

bool sndAuxCallbackPrepareReverbHI(HighQualityReverb* settings) {
    if (!active() || !settings) {
        unavailable(__func__);
        return false;
    }
    ++state.calls;
    pc::SND_AUX_REVERBHI prepared{};
    prepared.coloration = settings->coloration;
    prepared.mix = settings->mix;
    prepared.time = settings->time;
    prepared.damping = settings->damping;
    prepared.preDelay = settings->preDelay;
    prepared.crosstalk = settings->crosstalk;
    // The SDK checks normal ranges but converts pre-delay to whole samples.
    if (!std::isfinite(prepared.coloration) || !std::isfinite(prepared.mix) ||
        !std::isfinite(prepared.time) || !std::isfinite(prepared.damping) ||
        !std::isfinite(prepared.preDelay) || !std::isfinite(prepared.crosstalk) ||
        (prepared.preDelay != 0 && prepared.preDelay < 1.0f / 32000)) return false;
    if (!pc::sndPCAuxCallbackPrepareReverbHI(&prepared)) return false;
    auto [it, inserted] = reverbs.try_emplace(settings);
    // Replacing a live effect must not allocate or free memory under the render lock.
    pc::hwIRQEnterCritical();
    std::swap(it->second, prepared);
    pc::hwIRQLeaveCritical();
    if (!inserted) pc::sndAuxCallbackShutdownReverbHI(&prepared);
    return true;
}

void sndAuxCallbackReverbHI(u8 reason, SND_AUX_INFO* info, void* user) {
    auto* effect = findReverb(user);
    if (!effect || !info || reason != SND_AUX_REASON_BUFFERUPDATE) return;
    pc::SND_AUX_INFO buffers{};
    buffers.data.bufferUpdate = {info->left.data(), info->right.data(), info->surround.data()};
    pc::hwIRQEnterCritical();
    pc::sndPCAuxCallbackReverbHI(reason, &buffers, effect);
    pc::hwIRQLeaveCritical();
}

void sndAuxCallbackReverbSTD(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }
void sndAuxCallbackChorus(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }
void sndAuxCallbackDelay(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }

} // extern "C"
