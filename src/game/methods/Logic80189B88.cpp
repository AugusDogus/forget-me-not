#include "game/Field.h"
#include "dolphin/types.h"
#include "game/Virtual.h"
#include "game/SoundVoiceLayout.h"
#ifdef AWL_HOST
#include "game/RingBuffer.h"
#include "game/RouteSearch.h"
#endif

struct SND_AUX_INFO;
typedef void (*AuxCallback)(u8, SND_AUX_INFO*, void*);

struct SoundHooks {
    void* (*allocate)(u32);
    void (*release)(void*);
};

struct SoundEffect {
    s32 mode;
    u8 data[0x1E0];
};

struct SoundStudio {
    SoundEffect buses[2];
};

extern "C" {
extern void* (*lbl_8034BC18)(u32);
extern void (*lbl_8034BC1C)(void*);
void InitVolumeFade(void*, s32);
void SetMusicAndEffectsVolume(void*, s32, s32);
void ResetSoundAuxBuses(SoundStudio* studios);
void PrepareHighQualityReverb(SoundEffect*, f32, f32, f32, f32, f32, f32);
AuxCallback GetSoundAuxCallback(const SoundEffect*);
void sndSetHooks(SoundHooks* hooks);
s32 sndInit(u8 voices, u8 music, u8 sfx, u8 studios, u32 flags, u32 aramSize);
void sndVolume(u8 volume, u16 time, u8 group);
s32 OSGetSoundMode();
void OSSetSoundMode(s32);
void sndOutputMode(s32);
void sndSetAuxProcessingCallbacks(u8 studio, AuxCallback, void*, u8, u32, AuxCallback, void*, u8,
                                  u32);
void sndAuxCallbackReverbSTD(u8, SND_AUX_INFO*, void*);
void sndAuxCallbackReverbHI(u8, SND_AUX_INFO*, void*);
void sndAuxCallbackChorus(u8, SND_AUX_INFO*, void*);
void sndAuxCallbackDelay(u8, SND_AUX_INFO*, void*);

u8* ConstructSoundStudio(u8* self, u32 aramSize) {
    InitVolumeFade(self + 0x3C8, 0xFF);
    InitVolumeFade(self + 0x3D8, 0xFF);
    SoundHooks hooks;
    hooks.allocate = lbl_8034BC18;
    hooks.release = lbl_8034BC1C;
    sndSetHooks(&hooks);
    sndInit(64, 48, 16, 1, 0, aramSize);
    ResetSoundAuxBuses(reinterpret_cast<SoundStudio*>(self));
    sndVolume(127, 0, 0xFF);
    SetMusicAndEffectsVolume(self, 127, 0);
    switch (OSGetSoundMode()) {
    case 1:
    default:
        sndOutputMode(1);
        OSSetSoundMode(1);
        break;
    case 0:
        sndOutputMode(0);
        OSSetSoundMode(0);
        break;
    }
    return self;
}

void ResetSoundAuxBuses(SoundStudio* studios) {
    for (u8 i = 0; i < 1U; ++i) {
        for (s32 bus = 0; bus < 2; ++bus) {
            studios[i].buses[bus].mode = 4;
        }
    }
}

bool SetStudioReverb(SoundStudio* studios, u8 index, s32 bus, f32 time, f32 preDelay, f32 damping,
                 f32 coloration, f32 crosstalk, f32 mix) {
#ifdef AWL_HOST
    if (!studios || bus < 0) return false;
#endif
    SoundEffect* effect;
    if (index < 1U && bus < 2) {
        effect = &studios[index].buses[bus];
    } else {
        effect = NULL;
    }
    if (effect != NULL) {
        PrepareHighQualityReverb(effect, time, preDelay, damping, coloration, crosstalk, mix);
        SoundStudio* studio = &studios[index];
        sndSetAuxProcessingCallbacks(index, GetSoundAuxCallback(&studio->buses[0]), studio->buses[0].data,
                                     0xFF, 0, GetSoundAuxCallback(&studio->buses[1]), studio->buses[1].data,
                                     0xFF, 0);
#ifdef AWL_HOST
        return effect->mode == 1;
#else
        return true;
#endif
    }
    return false;
}

AuxCallback GetSoundAuxCallback(const SoundEffect* effect) {
    switch (effect->mode) {
    case 0:
        return sndAuxCallbackReverbSTD;
    case 1:
        return sndAuxCallbackReverbHI;
    case 2:
        return sndAuxCallbackChorus;
    case 3:
        return sndAuxCallbackDelay;
    default:
        return NULL;
    }
}

#ifdef AWL_HOST
static u8 bankRegistry[12], groupRegistry[12];
static RingBuffer bankPool[1], groupPool[1];
#else
static u8 bankRegistry[12], bankPool[36], groupRegistry[12], groupPool[36];
#endif
void* ConstructRingBuffer(void*);
void DestroyObjectPool(void*, s32);
void __register_global_object(void*, void (*)(void*, s32), void*);

void InitSoundArchivePools() {
    __register_global_object(ConstructRingBuffer(bankPool), DestroyObjectPool, bankRegistry);
    __register_global_object(ConstructRingBuffer(groupPool), DestroyObjectPool, groupRegistry);
}

u32 sndFXStartEx(u16, u8, u8, u8);
u8 sndFXKeyOff(u32);
#ifdef AWL_HOST
u32 sndSeqPlayEx(u16, u16, void*, void*, u8, u32);
#else
u32 sndSeqPlayEx(u16, u16, void*, void*, u8);
#endif
void sndStreamMixParameterEx(u32, u8, u8, u8, u8, u8);

bool StartSoundEffectVoice(void* self, u8 volume, u8 pan, u8 studio) {
    using namespace SoundVoiceLayout;
    if (Field<u32>(self, Id) != 0xFFFFFFFF) {
        return false;
    }
    u32 voice = sndFXStartEx(Field<u16>(self, Effect), volume, pan, studio);
    Field<u32>(self, Id) = voice;
    *Field<u32*>(self, Output) = voice;
    return Field<u32>(self, Id) != 0xFFFFFFFF;
}

u8 ReleaseSoundEffectVoice(void* self) {
    using namespace SoundVoiceLayout;
    u32 voice = Field<u32>(self, Id);
    if (voice == 0xFFFFFFFF) {
        return true;
    }
    u8 stopped = sndFXKeyOff(voice);
    if (stopped) {
        Field<u32>(self, Id) = 0xFFFFFFFF;
        *Field<u32*>(self, Output) = 0xFFFFFFFF;
    }
    return stopped;
}

#ifdef AWL_HOST
bool StartSongSequence(u8* self, u32 bytes) {
#else
bool StartSongSequence(u8* self) {
#endif
    using namespace SoundVoiceLayout;
    if (Field<u32>(self, Id) != 0xFFFFFFFF) {
        return false;
    }
#ifdef AWL_HOST
    u32 sequence = sndSeqPlayEx(Field<u16>(self, Effect), Field<u16>(self, Song),
                                Field<void*>(self, Data), self + Parameters, 0, bytes);
#else
    u32 sequence = sndSeqPlayEx(Field<u16>(self, Effect), Field<u16>(self, Song),
                                Field<void*>(self, Data), self + Parameters, 0);
#endif
    Field<u32>(self, Id) = sequence;
    *Field<u32*>(self, Output) = sequence;
    return Field<u32>(self, Id) != 0xFFFFFFFF;
}

#ifndef AWL_HOST
void ApplyMonoStreamMix(void* self) {
    u8 volume = Field<u8>(self, 0x9F);
    if (Field<s32>(self, 0x20) == 7) {
        volume = 0;
    }
    u32 stream = Field<u32>(self, 0x18);
    if (stream != 0xFFFFFFFF) {
        sndStreamMixParameterEx(stream, volume, Field<u8>(self, 0xA0), 0, Field<u8>(self, 0xA1),
                                Field<u8>(self, 0xA2));
    }
}
#endif
}

#ifdef AWL_HOST
extern "C" f32 EvaluateRoutePointCost(RouteSearch* self, u32 offset) {
    if (!self->evaluator) return 0.0f;
    return self->evaluator->Invoke(self->map->NodeAt(offset)->id);
}
#else
extern "C" f32 EvaluateRoutePointCost(void* self, u32 offset) {
    Method1<0, 0xC, f32, u32>* evaluator = Field<Method1<0, 0xC, f32, u32>*>(self, 8);
    if (evaluator) {
        u8* data = Field<u8*>(Field<void*>(self, 4), 4);
        u8* node = data + (offset + Field<u32>(data, 0x10));
        return evaluator->Invoke(Field<u32>(node, 8));
    }
    return 0.0f;
}
#endif

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_8018B06C = InitSoundArchivePools;
