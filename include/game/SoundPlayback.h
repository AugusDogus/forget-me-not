#ifndef GAME_SOUND_PLAYBACK_H
#define GAME_SOUND_PLAYBACK_H

#include "dolphin/mtx.h"
#include "game/List.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "dolphin/dvd.h"
#include "game/ResourceArchive.h"
#include "game/Task.h"
#endif

struct SoundControl;

struct SoundVoice {
#ifdef AWL_HOST
    u8 data[sizeof(ListNode<void>) + sizeof(u32)];
#else
    u8 data[0x18];
#endif
    u32 handle;
};

struct DiscStream {
#ifdef AWL_HOST
    u8 data[2 * sizeof(DVDFileInfo) + 2 * sizeof(DVDCommandBlock) + sizeof(u32)];
#else
    u8 data[0xDC];
#endif
    bool playing;
};

struct SoundManager {
#ifdef AWL_HOST
    u8 data[sizeof(Task) + 2 * sizeof(void*)];
    SoundControl* voices;
    u8 field58[sizeof(ResourceArchive)];
#else
    u8 data[0x54];
    SoundControl* voices;
    u8 field58[0x28];
#endif
    DiscStream stream;
};

extern "C" {
extern SoundManager* gSoundManager;
SoundVoice* FindNextSongSequence(SoundControl*, u16, SoundVoice*);
s32 PlaySoundEffect(SoundManager*, u16, u32*);
s32 PlaySoundSequence(SoundManager*, u16, u8, u32*);
bool RequestDiscStreamByIndex(SoundManager*, s32);
void SetDiscStreamVolume(DiscStream*, u8, u16);
u8 sndFXCtrl(u32, u8, u8);
void sndSeqVolume(u8, u16, u32, u8);
SoundVoice* FindNextSoundEffectVoice(SoundControl*, u16, SoundVoice*);
u8 ReleaseSoundEffectVoice(SoundVoice*);
s32 StopMatchingSoundSequence(SoundManager*, s32, SoundVoice*);
bool StopManagedDiscStream(SoundManager*);
}

struct SoundKey {
    enum Type { Effect = 1, Sequence = 2, Disc = 4 };

    s32 type;
    u16 id;

    void Select(u32 code) {
        type = code >> 16;
        id = static_cast<u16>(code);
    }

    void Play();
    bool Playing();
    void Stop() const;
    void SetVolume(f32 volume) const;
};

extern "C" void SetSoundKeyVolume(SoundKey*, f32);

struct SoundFade {
    f32 initial, target;
    s64 start;
    u32 duration;

    SoundFade() { Reset(); }

    void Reset() {
        initial = 0.0f;
        target = 0.0f;
        start = 0;
        duration = 0;
    }

    f32 Progress() const;
    f32 Value() const;
    void Start(f32 from, f32 to, f32 ms);
    void Set(f32 value, u32 ms);
};

struct MapSoundSettings {
    SoundKey key;
    f32 volume;
    f32 step;
    s32 mode;
    s32 interval;
    s32 variation;
    u8 flags;
    s32 category;
    Vec position;
    f32 radius;
    s32 condition;
    s32 period;
    s32 roomGroup;
    s32 modifier;
    s32 room;
    bool playing;
    s32 elapsed;
    s32 delay;
};

struct MapSound : ListNode<MapSound>, MapSoundSettings {
    enum Region { Positional = 0x10003, Everywhere = 0x20000 };

    SoundFade fade;
    SoundFade playback;
    bool firstUpdate;

    void* operator new(size_t, const char*, s32);
    void operator delete(void*);
    MapSound();
    virtual ~MapSound();

    void Reset() {
        key.type = 0;
        mode = 1;
        volume = 0.0f;
        step = 1.0f;
        category = Everywhere;
        condition = 12;
        period = 6;
        roomGroup = 0;
        modifier = 0;
        room = 0;

        playing = false;
        elapsed = 0;
        delay = 0;
        playback.Reset();
        firstUpdate = true;
        fade.Reset();
    }

    void StopPlayback() {
        key.Stop();
        playing = false;
        elapsed = 0;
    }
};

inline MapSound::MapSound() : ListNode<MapSound>(this) { Reset(); }

inline void SoundKey::Stop() const {
    switch (type) {
    case Effect: {
        u16 soundId = id;
        SoundManager* sound = gSoundManager;
        SoundVoice* voice = NULL;
        SoundVoice* next;
        while ((voice = next = FindNextSoundEffectVoice(sound->voices, soundId, voice)) != NULL) {
            ReleaseSoundEffectVoice(next);
        }
        break;
    }
    case Sequence:
        StopMatchingSoundSequence(gSoundManager, id, NULL);
        break;
    case Disc:
        StopManagedDiscStream(gSoundManager);
        break;
    }
}

extern "C" s64 OSGetTime();
#ifndef AWL_HOST
extern u32 __OSBusClock : 0x800000F8;
#endif

static inline s64 NowMilliseconds() {
    return OSGetTime() / ((__OSBusClock / 4) / 1000);
}

inline f32 SoundFade::Progress() const {
    return duration == 0 ? 1.0 : static_cast<f64>(NowMilliseconds() - start) / duration;
}

inline f32 SoundFade::Value() const {
    f32 t = duration == 0 ? 1.0 : static_cast<f64>(NowMilliseconds() - start) / duration;
    if (t >= 1.0f) {
        return target;
    }
    return initial + t * (target - initial);
}

inline void SoundFade::Set(f32 value, u32 ms) {
    initial = Value();
    target = value;
    start = NowMilliseconds();
    duration = ms;
}

inline void SoundFade::Start(f32 from, f32 to, f32 ms) {
    initial = from;
    target = to;
    start = NowMilliseconds();
    duration = static_cast<u32>(ms);
}

struct MapSoundListener {
#ifdef AWL_HOST
    u8 field00[sizeof(Task)];
#else
    u8 field00[0x4C];
#endif
    bool enabled;
    AreaResult levels[16];
    IntrusiveList<MapSound> sounds;
    MapSound special;
    MapSound second;
    Vec listener;
    s32 room;
    SoundFade volume;
    bool playing;
    s32 delay;
};

struct SoundLevel {
    f32 value, maximum, minimum;

    void Reset();
    void Set(f32 amount);
    void Add(f32 amount);
    void Subtract(f32 amount);
};

extern "C" {
extern SoundLevel daytimeMapVolume, residentMapSoundAttenuation;
extern u32 mapRecordTrackCode;
extern bool lbl_80349444;
f32 GetMapSoundRoomVolume(const MapSound*, s32);
}

#endif
