#include "game/Directions.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/SoundPlayback.h"
#include "game/Task.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/RingBuffer.h"
#include <new>
#endif

inline void SoundKey::Play() {
    switch (type) {
    case Effect:
        PlaySoundEffect(gSoundManager, id, NULL);
        break;
    case Sequence:
        PlaySoundSequence(gSoundManager, id, 0, NULL);
        break;
    case Disc:
        RequestDiscStreamByIndex(gSoundManager, id);
        break;
    }
}

inline bool SoundKey::Playing() {
    SoundManager* sound = gSoundManager;
    switch (type) {
    case Effect:
        return FindNextSoundEffectVoice(sound->voices, id, NULL) != NULL;
    case Sequence:
        return FindNextSongSequence(sound->voices, id, NULL) != NULL;
    case Disc:
        return sound->stream.playing;
    }
    return false;
}

inline void SoundKey::SetVolume(f32 volume) const {
    switch (type) {
    case Effect: {
        u16 soundId = id;
        SoundManager* sound = gSoundManager;
        SoundVoice* voice = NULL;
        SoundVoice* next;
        while ((voice = next = FindNextSoundEffectVoice(sound->voices, soundId, voice)) != NULL) {
            sndFXCtrl(next->handle, 7, static_cast<u8>(127.0f * volume));
        }
        break;
    }
    case Sequence: {
        SoundVoice* voice = FindNextSongSequence(gSoundManager->voices, id, NULL);
        if (voice) {
            sndSeqVolume(static_cast<u8>(127.0f * volume), 8, voice->handle, 0);
        }
        break;
    }
    case 3:
        break;
    case Disc: {
        DiscStream* stream = &gSoundManager->stream;
        if (stream) {
            SetDiscStreamVolume(stream, static_cast<u8>(127.0f * volume), 0);
        }
        break;
    }
    }
}

struct Task8014E150;

inline void SoundLevel::Reset() {
    minimum = 0.0f;
    maximum = 1.0f;
    value = 0.0f;
    if (value < minimum) {
        value = minimum;
    } else if (maximum < value) {
        value = maximum;
    }
}

// The two level controls precede the map sound pool and its destructor registration.
extern "C" {
SoundLevel daytimeMapVolume, residentMapSoundAttenuation;
u8 lbl_802FC488[0xC];
#ifdef AWL_HOST
RingBuffer mapSoundPool[1];
#else
u8 mapSoundPool[0x24];
#endif
extern Task8014E150* gMapSoundListener;

u32 mapRecordTrackCode;
bool lbl_80349444;
f32 lbl_80349448;

extern s32 lbl_803487E0;
extern s32 lbl_803487E4;
enum { DiscType = SoundKey::Disc << 16 };
u32 randomSounds[] = {DiscType | 12, DiscType | 13, DiscType | 14};

void ReleaseRingBufferStorage(void*);
void InitializeRingBuffer(void*, u8**, u32, u32, u8*);
void FreeRingBufferSlot(void*, void*);
void PopulateMapSoundBank(Task8014E150*);
void ShutdownMapSoundListener(Task8014E150*);
void AddMapSoundCopy(Task8014E150*, const MapSound*);
}

struct Task8014E150 : Task, Singleton<Task8014E150, &gMapSoundListener> {
    Task8014E150();
    virtual ~Task8014E150();
    virtual s32 BeginUpdate(u32);
    virtual s32 LateUpdate(u32);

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

static inline void ApproachVolume(f32& current, f32 target, f32 step) {
    if (current < target) {
        current += step;
        if (current > target) {
            current = target;
        }
    } else if (current > target) {
        current -= step;
        if (current < target) {
            current = target;
        }
    }
}

static inline void MuteSilentArea(const MapSound* sound, AreaResult* area) {
    if (0.0f == sound->volume) {
        area->zone = AreaResult::Outside;
        area->weight = 0.0f;
    }
}

extern "C" void UpdateMapSoundPlayback(MapSound* self, AreaResult* area, s32 room, f32 volume) {
    SoundKey& key = self->key;
    volume *= self->fade.Value();
    switch (self->modifier) {
    case 1:
        volume *= daytimeMapVolume.value;
        break;
    case 2:
        volume *= 1.0f - residentMapSoundAttenuation.value;
        break;
    case 3:
        if (self->fade.Progress() >= 1.0f) {
            f32 current = self->fade.Value();
            f32 target = GetMapSoundRoomVolume(self, room);
            ApproachVolume(current, target, 1.0f / 150.0f);
            self->fade.Set(current, 0);
            volume = self->fade.Value();
        }
        break;
    }

    if (volume <= 0.0f) {
        volume = 0.0f;
    }
    if (self->step >= 1.0f) {
        self->volume = volume;
    } else {
        ApproachVolume(self->volume, volume, self->step);
    }

    switch (self->mode) {
    case 3:
    case 4:
        MuteSilentArea(self, area);
        if (!self->playing && area->zone == AreaResult::Inside) {
            self->playing = true;
        }
        if (self->playing == true && area->zone == AreaResult::Outside) {
            self->playing = false;
        }
        if (self->playing) {
            if (self->elapsed == 0) {
                self->delay = self->interval;
                if (self->variation > 0) {
                    self->delay += NextRandom() % (self->variation + 1);
                }
            }
            ++self->elapsed;
            if (self->elapsed >= self->delay) {
                self->elapsed = 0;
                key.Play();
            }
        }
        if (self->mode == 3) {
            key.SetVolume(area->weight * self->volume);
        } else {
            key.SetVolume(self->volume);
        }
        break;
    case 1:
    case 5:
        MuteSilentArea(self, area);
        if (!self->playing && area->zone == AreaResult::Inside && !key.Playing()) {
            self->playing = true;
            if (self->mode == 5) {
                s32 first = lbl_803487E0;
                s32 index = first + NextRandom() % (lbl_803487E4 - first + 1);
                u32 sound = randomSounds[index];
                key.Select(sound);
            }
            key.Play();
        }
        if (self->playing == true && area->zone == AreaResult::Outside) {
            self->playing = false;
            key.Stop();
        }
        if (self->playing) {
            key.SetVolume(area->weight * self->volume);
        }
        break;
    case 2: {
        f32 ms;
        if (self->firstUpdate) {
            self->firstUpdate = false;
            ms = 0.0f;
        } else {
            ms = 5000.0f;
        }
        if (!self->playing && area->zone == AreaResult::Inside) {
            self->playing = true;
            self->playback.Start(0.0f, 1.0f, ms);
        }
        if (self->playing == true && area->zone == AreaResult::Outside) {
            self->playing = false;
            self->playback.Start(1.0f, 0.0f, ms);
        }
        SetSoundKeyVolume(&key, self->volume * self->playback.Value());
        break;
    }
    }
}

extern "C" f32 GetMapSoundRoomVolume(const MapSound* self, s32 room) {
    switch (self->roomGroup) {
    case 0:
        switch (room) {
        case 1:
            return 1.0f;
        }
        break;
    case 9:
        if (room == self->room) {
            return 1.0f;
        }
        break;
    case 1:
        switch (room) {
        case 3:
        case 4:
        case 5:
        case 6:
            return 1.0f;
        case 1:
            return lbl_80349448;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            return 0.5f * lbl_80349448;
        }
        break;
    case 2:
        switch (room) {
        case 1:
            return 1.0f;
        case 15:
            return 1.0f;
        }
        break;
    case 3:
        switch (room) {
        case 1:
            return 1.0f;
        case 18:
            return 1.0f;
        case 19:
            return 0.5f;
        }
        break;
    case 4:
        switch (room) {
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
            return 1.0f;
        }
        break;
    case 5:
        switch (room) {
        case 1:
            return 1.0f;
        case 27:
            return 0.6f;
        case 28:
            return 0.6f;
        case 29:
            return 0.6f;
        case 31:
            return 1.0f;
        case 32:
            return 0.8f;
        }
        break;
    case 6:
        switch (room) {
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
            return 1.0f;
        }
        break;
    case 7:
        switch (room) {
        case 42:
        case 43:
        case 44:
            return 1.0f;
        }
        break;
    case 8:
        switch (room) {
        case 33:
        case 34:
            return 1.0f;
        }
        break;
    case 10:
        switch (room) {
        case 1:
            return 1.0f;
        default:
            return 0.5f;
        }
    case 11:
        return 0.0f;
    }
    return 0.0f;
}

#ifndef AWL_HOST
inline
#endif
void MapSound::operator delete(void* p) {
    FreeRingBufferSlot(mapSoundPool, p);
}

#ifndef AWL_HOST
inline
#endif
MapSound::~MapSound() {}

Task8014E150::Task8014E150() : Singleton<Task8014E150, &gMapSoundListener>(this) {
    enabled = false;
}

#ifdef AWL_HOST
extern "C" MapSound* ConstructMapSound(MapSound* storage) {
    return ::new (storage) MapSound;
}

extern "C" void AwlCreateSoundListener(const char* source, int line) {
    new (source, line) Task8014E150;
}

extern "C" s32 LateUpdateMapSoundListener(Task8014E150*, u32);
s32 Task8014E150::LateUpdate(u32 events) { return LateUpdateMapSoundListener(this, events); }
#endif

Task8014E150::~Task8014E150() {
    ShutdownMapSoundListener(this);
}

extern "C" void InitializeMapSoundListener(Task8014E150* self) {
    if (!self->enabled) {
        self->enabled = true;
        gTasks->Register(self, 4);
        self->volume.Set(1.0f, 0);
        self->playing = true;
        self->delay = 0;
        CopyVector(&self->listener, &origin);
        self->room = 1;
        mapRecordTrackCode = 0;
        lbl_80349444 = false;
        daytimeMapVolume.Reset();
        residentMapSoundAttenuation.Reset();
        lbl_80349448 = 1.0f;
        InitializeRingBuffer(mapSoundPool, NULL, 64, sizeof(MapSound), NULL);
        self->sounds.ClearLinks();
        PopulateMapSoundBank(self);
    }
}

extern "C" void ShutdownMapSoundListener(Task8014E150* self) {
    if (self->enabled) {
        self->enabled = false;
        MapSound* sound;
        ListNode<MapSound>* end = &self->sounds.tail;
        for (ListNode<MapSound>* it = self->sounds.head.next; it != end; it = it->next) {
            sound = it->value;
            if (sound->playing) {
                sound->StopPlayback();
            }
        }
        self->sounds.ClearLinks();
        ReleaseRingBufferStorage(mapSoundPool);
        static_cast<ScheduledTask*>(self)->Unlink();
        static_cast<DrawTask&>(*self).Unlink();
    }
}

extern "C" void AddRoomMapSound(Task8014E150* self, u32 key, s32 room) {
    MapSound sound;
    sound.Reset();
    sound.key.Select(key);
    sound.roomGroup = 9;
    sound.room = room;
    AddMapSoundCopy(self, &sound);
}
