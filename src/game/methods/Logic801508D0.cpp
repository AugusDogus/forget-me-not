#include "game/Field.h"
#include "game/Scene.h"
#include "game/SoundPlayback.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#endif

extern "C" {
extern u8 mapSoundPool[];
extern SceneController* gSceneController;
#ifndef AWL_HOST
extern void* gEventManager;
#endif
extern MapSoundListener* gMapSoundListener;
void* AllocateRingBufferSlot(void*, const char*, s32);
void UpdateMapSoundListener(MapSoundListener*);
}

inline void* MapSound::operator new(size_t, const char* file, s32 line) {
    return AllocateRingBufferSlot(mapSoundPool, file, line);
}

struct MapSoundListenerTask : Task {
    bool enabled;
};

struct MapSoundSetting {
    u32 key;
    f32 seconds;
};

// A packed key stores the voice type in the upper half and the effect ID below.
static const u32 EffectType = SoundKey::Effect << 16;
extern const MapSoundSetting mapSoundSettings[12] = {
    {EffectType | 276, 1.0f}, {EffectType | 277, 1.0f}, {EffectType | 278, 1.0f},
    {EffectType | 272, 1.0f}, {EffectType | 273, 1.0f}, {EffectType | 274, 1.0f},
    {EffectType | 266, 1.0f}, {EffectType | 267, 1.0f}, {EffectType | 268, 1.0f},
    {EffectType | 269, 1.0f}, {EffectType | 270, 1.0f}, {EffectType | 271, 1.0f},
};

extern "C" {
MapSound* FindMapSoundByRegion(MapSoundListener* self, s32 category) {
    ListNode<MapSound>* end = &self->sounds.tail;
    for (ListNode<MapSound>* node = self->sounds.head.next; node != end; node = node->next) {
        MapSound* sound = node->value;
        if (sound->category == category) {
            return sound;
        }
    }
    return NULL;
}

MapSound* AllocateMapSound(MapSoundListener* self);

void AddMapSoundCopy(MapSoundListener* self, const MapSound* source) {
    MapSound* sound = AllocateMapSound(self);
    if (sound) {
        static_cast<MapSoundSettings&>(*sound) = *source;
        sound->fade = source->fade;
        sound->playback = source->playback;
        sound->firstUpdate = source->firstUpdate;
        self->sounds.Append(sound);
    }
}

MapSound* AllocateMapSound(MapSoundListener*) {
    return new ("MapSoundListener.cpp", 2085) MapSound;
}

void RegisterCropMapSound(MapSoundListener* self, MapSound* sound, const Vec& position, s32 index,
                          f32 radius) {
    const MapSoundSetting& setting = mapSoundSettings[index];
    sound->Reset();
    if (setting.seconds > 0.0f) {
        sound->mode = 3;
        sound->interval = static_cast<s32>(setting.seconds) * 30;
        sound->variation = 0;
        sound->mode = 4;
    } else {
        sound->mode = 1;
    }
    sound->key.type = setting.key >> 16;
    sound->key.id = static_cast<u16>(setting.key);
    sound->category = MapSound::Positional;
    sound->position.x = position.x;
    sound->position.y = position.y;
    sound->position.z = position.z;
    sound->radius = radius;
    if (sound->playing) {
        sound->StopPlayback();
    }
    sound->Detach();
    f32 target = GetMapSoundRoomVolume(sound, self->room);
    sound->fade.initial = sound->fade.Value();
    sound->fade.target = target;
    sound->fade.start = NowMilliseconds();
    sound->fade.duration = 0;
    self->sounds.Append(sound);
}

void StopCropMapSound(MapSoundListener*, MapSound* sound) {
    if (sound->playing) {
        sound->StopPlayback();
    }
    sound->Detach();
}

s32 ScheduleMapSoundListenerUpdate(MapSoundListenerTask* self, u32) {
    if (!self->enabled) {
        return 0;
    }
    switch (gSceneController->currentScene) {
    case 4:
    case 6:
        break;
    default:
        return 0;
    }
    gTasks->UpdateQueue::Register(self, 5);
    return 0;
}

s32 LateUpdateMapSoundListener(MapSoundListener* self, u32) {
#ifdef AWL_HOST
    const bool idle = gEventManager->script.Idle();
#else
    bool idle = false;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        idle = true;
    }
#endif
    if (!idle) {
        self->delay = 0;
    } else if (1.0f != self->volume.target) {
        if (self->delay >= 5) {
            gMapSoundListener->volume.Set(1.0f, 500);
        } else {
            self->delay++;
        }
    }
    UpdateMapSoundListener(self);
    return 0;
}
}
