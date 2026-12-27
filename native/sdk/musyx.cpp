#include "sdk/musyx.h"

#include "bytes.h"
#include "sdk/os.h"

#include <SDL3/SDL_error.h>
#include <math.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <optional>
#include <unordered_map>

// MusyX's native s64/u64 typedefs differ from the game's on LP64.
namespace pc {
#include "musyx_pc.inc"
#include <musyx/hardware.h>
} // namespace pc

namespace {
using namespace awl::musyx;
enum class Group { Silent, Effects };
Stats state;
Output requested;
struct LoadedGroup {
    Group kind;
    u16 id;
};
std::array<LoadedGroup, 128> groups;
SndUploadCallback upload;

// Scripts can wait for a sequence handle even with music disabled. Keep only
// its lifetime, without passing sequence data or samples to the effects mixer.
struct Cue {
    u32 id = invalidId;
    u16 group{};
    std::optional<OSTime> stop;
};
std::array<Cue, SND_MAX_SEQINSTANCES> cues;
u32 nextCue;

Cue* findCue(u32 id) {
    for (auto& cue : cues) {
        if (cue.stop && *cue.stop <= awl::os::now()) cue = {};
        if (cue.id == id) return &cue;
    }
    return nullptr;
}

// The 32-bit game's listener buffer cannot hold the native linked-list pointers.
std::unordered_map<void*, pc::SND_LISTENER> listeners;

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
        std::fputs("hmawl: MusyX initialization failed. Continuing without sound effects.\n", stderr);
        return;
    }
    if (requested == Output::Device && !pc::sndPCStartAudio()) {
        std::fprintf(stderr, "hmawl: Cannot open audio output (%s). Continuing without sound effects.\n",
                     SDL_GetError());
        pc::sndPCQuit();
        return;
    }
    state.output = requested;
}

// Project offsets are absolute within the big-endian .proj section. Song
// groups stay on the game's stack without uploading their sample payloads.
std::optional<Group> classify(awl::Bytes project, u16 id) {
    if (!active()) return Group::Silent;
    for (std::size_t offset = 0; offset + 8 <= project.size();) {
        const auto next = awl::be32(project, offset);
        const auto type = awl::be16(project, offset + 6);
        if (type > 1 || next < offset + (type ? 32 : 40) || next > project.size() - 4) return {};
        if (awl::be16(project, offset + 4) == id) return type == 1 ? Group::Effects : Group::Silent;
        offset = next;
    }
    return {};
}
} // namespace

awl::musyx::Stats awl::musyx::stats() { return state; }
void awl::musyx::configure(Output output) { requested = output; }

bool awl::musyx::render(std::span<s16> stereo) {
    return state.output == Output::Offline && stereo.size() % 2 == 0 &&
           pc::sndPCRender(stereo.data(), stereo.size() / 2);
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
    if (active()) pc::sndPCQuit();
    state.output = Output::Silent;
    state.initialized = false;
    state.groups = 0;
    cues.fill({});
    nextCue = 0;
    upload = nullptr;
    listeners.clear();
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
    const auto group = classify({static_cast<const u8*>(project), projectSize}, id);
    if (!group) return false;
    if (*group == Group::Effects) {
        // Only the original game's bounded DVD callback supplies sample bytes.
        if (samples || !upload) return false;
        const pc::SND_PC_GROUP_ASSETS assets{{project, projectSize}, {pool, poolSize},
                                             {directory, directorySize}, {nullptr, SIZE_MAX}};
        pc::SND_PC_ASSET_ERROR error{};
        if (!pc::sndPCValidateGroup(&assets, &error)) {
            std::fprintf(stderr, "hmawl: Cannot load effect group %u (%s offset %zu, %s). Check the disc image.\n",
                         id, error.section, error.offset, error.reason);
            return false;
        }
        if (!pc::sndPCPushGroup(project, id, nullptr, directory, pool)) return false;
    }
    groups[state.groups++] = {*group, id};
    return true;
}

bool sndPopGroup() {
    ++state.calls;
    if (!state.groups) return false;
    const auto group = groups[state.groups - 1];
    if (group.kind == Group::Effects && !pc::sndPCPopGroup()) return false;
    for (auto& cue : cues)
        if (cue.group == group.id) cue = {};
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

u32 sndSeqPlayEx(u16 group, u16, void* data, void*, u8 studio) {
    ++state.sequences;
    const auto loaded = [group](const LoadedGroup& entry) {
        return entry.kind == Group::Silent && entry.id == group;
    };
    if (!data || studio || !std::any_of(groups.begin(), groups.begin() + state.groups, loaded))
        return unavailable(__func__);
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
    return id != invalidId && findCue(id);
}
void sndSeqStop(u32 id) {
    ++state.calls;
    if (auto* cue = findCue(id)) *cue = {};
}
void sndSeqPause(u32) { ++state.calls; }
void sndSeqContinue(u32) { ++state.calls; }
void sndSeqSpeed(u32, u16) { ++state.calls; }
void sndSeqVolume(u8, u16 duration, u32 id, u8 mode) {
    ++state.calls;
    if (auto* cue = findCue(id); id != invalidId && cue) {
        if ((mode & SND_SEQVOL_MODEMASK) == SND_SEQVOL_STOP)
            cue->stop = awl::os::now() + OSTime(duration) * (__OSBusClock / 4000);
        else
            cue->stop.reset();
    }
}

u32 sndStreamAllocEx(u8, void*, u32, u32, u8, u8, u8, u8, u8, u8, u32, SndRefillCallback, uaddr,
                     void*) {
    ++state.streams;
    return unavailable(__func__);
}

void sndStreamFree(u32) { ++state.calls; }
void sndStreamDeactivate(u32) { ++state.calls; }
bool sndStreamActivate(u32) { ++state.calls; return false; }
void sndStreamMixParameterEx(u32, u8, u8, u8, u8, u8) { ++state.calls; }
void sndStreamFrq(u32, u32) { ++state.calls; }
void sndStreamADPCMParameter(u32, void*) { ++state.calls; }
void sndStreamARAMUpdate(u32, u32, u32, u32, u32) { ++state.calls; }

void sndSetAuxProcessingCallbacks(u8, SndAuxCallback, void*, u8, u32, SndAuxCallback, void*, u8, u32) {
    ++state.calls;
}

bool sndAuxCallbackPrepareReverbHI(HighQualityReverb*) {
    unavailable(__func__);
    return false;
}

void sndAuxCallbackReverbSTD(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }
void sndAuxCallbackReverbHI(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }
void sndAuxCallbackChorus(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }
void sndAuxCallbackDelay(u8, SND_AUX_INFO*, void*) { unavailable(__func__); }

} // extern "C"
