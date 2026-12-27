#pragma once

#include "dolphin/types.h"
#include "game/HighQualityReverb.h"

#include <span>

namespace awl::musyx {

inline constexpr u32 invalidId = 0xffffffff;
enum class Output { Silent, Offline, Device };

struct Stats {
    u64 calls{}, volumeChanges{}, groupAssignments{}, listenerUpdates{};
    u64 effects{}, sequences{}, streams{}, unavailable{};
    const char* firstUnavailable{};
    u32 groups{}, aramBytes{};
    s32 outputMode{};
    u8 musicVolume{}, effectsVolume{};
    bool initialized{}, paused{};
    Output output{};
};

Stats stats();
void configure(Output output);
void setLevels(int master, int music, int effects);
void pause(bool paused);
bool render(std::span<s16> stereo);
void pump();

} // namespace awl::musyx

struct SND_AUX_INFO {
    std::span<s32, 160> left, right, surround;
};
struct SoundHooks;
using SndAuxCallback = void (*)(u8, SND_AUX_INFO*, void*);
using SndUploadCallback = void* (*)(u32, u32);
using SndRefillCallback = u32 (*)(void*, u32, void*, u32, uaddr);

extern "C" {
void sndSetHooks(SoundHooks*);
s32 sndInit(u8 voices, u8 music, u8 effects, u8 studios, u32 flags, u32 aramSize);
void sndQuit();
void sndSilence();
void sndOutputMode(s32 mode);
void sndVolume(u8 volume, u16 duration, u8 group);
void sndMasterVolume(u8 volume, u16 duration, u8 music, u8 effects);
void sndFXAssignVolGroup2FXId(u16 effect, u8 group);
void sndSetSampleDataUploadCallback(SndUploadCallback, u32);
bool sndPushGroup(void* project, u16 id, void* samples, void* directory, void* pool,
                  u32 projectSize, u32 directorySize, u32 poolSize);
bool sndPopGroup();
u8 sndAddListenerEx(void*, void*, void*, void*, void*, f32, f32, f32, f32, u32, u8, void*);
u8 sndUpdateListener(void*, void*, void*, void*, void*, u8, void*);
u8 sndRemoveListener(void*);
u32 sndAddEmitterEx(void*, void*, void*, f32, f32, u32, u16, u16, u8, u8, void*);
u32 sndFXStartEx(u16, u8, u8, u8);
u32 sndFXCheck(u32);
u8 sndFXKeyOff(u32);
u8 sndFXCtrl(u32, u8, u8);
u32 sndSeqPlayEx(u16 group, u16 song, void* data, void* parameters, u8 studio, u32 bytes);
u8 sndSeqGetValid(u32);
void sndSeqStop(u32);
void sndSeqPause(u32);
void sndSeqContinue(u32);
void sndSeqSpeed(u32, u16);
void sndSeqVolume(u8, u16, u32, u8);
u32 sndStreamAllocEx(u8, void*, u32, u32, u8, u8, u8, u8, u8, u8, u32, SndRefillCallback, uaddr,
                     void*);
void sndStreamFree(u32);
void sndStreamDeactivate(u32);
bool sndStreamActivate(u32);
void sndStreamMixParameterEx(u32, u8, u8, u8, u8, u8);
void sndStreamFrq(u32, u32);
void sndStreamADPCMParameter(u32, void*);
void sndStreamARAMUpdate(u32, u32, u32, u32, u32);
void sndSetAuxProcessingCallbacks(u8, SndAuxCallback, void*, u8, u32, SndAuxCallback, void*, u8, u32);
bool sndAuxCallbackPrepareReverbHI(HighQualityReverb*);
void sndAuxCallbackReverbSTD(u8, SND_AUX_INFO*, void*);
void sndAuxCallbackReverbHI(u8, SND_AUX_INFO*, void*);
void sndAuxCallbackChorus(u8, SND_AUX_INFO*, void*);
void sndAuxCallbackDelay(u8, SND_AUX_INFO*, void*);
}
