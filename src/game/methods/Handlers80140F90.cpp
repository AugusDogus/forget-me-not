#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/RecordPlayerSelection.h"
#include "game/ResidentMotion.h"
#include "game/SaveDataManager.h"
#include "game/Scene.h"
#include "game/ScheduleController.h"
#include "game/Virtual.h"
#include "game/Wind.h"
#ifdef AWL_HOST
#include "game/EraseManager.h"
#endif

struct AnimalActors;
struct EffectManager;
struct EventTrack;
struct MapWorld;
struct SoundSystem;
struct TexturePalette;
struct Weather;

struct EraseFade {
    u32 field00;
    s32 level;
};

struct MotionCommandReader {
    virtual ~MotionCommandReader();
    virtual u16 MinDuration() const = 0;
    virtual u16 MaxDuration() const = 0;
    virtual u8 Interval() const = 0;
    virtual s32 ActionId(s32 kind) const = 0;
};

struct MotionCommand;
struct MotionRule;

struct AnimationPlayer {
    EventTrack* track;
    f32 current;
    f32 previous;
    Vec* position;
    Vec* direction;
    void* model;
};

extern "C" {
u8 IsBarnActorId(s32);
u8 IsCoopActorId(s32);
s32 GetWeatherState(const Weather*);
u32 GetMapGroundFlags(MapWorld*, const Vec*);
s32 GetActorIdForAnimal(AnimalActors*, s32);
void CreateWorldEffect(EffectManager*, s32, Vec*, Vec*, Vec*, Vec*, f32);
s32 PlaySoundEffect(SoundSystem*, u16, u32);
s32 FindStaticActorId(s32, s32);
void CloseDisplayTexturePalette(TexturePalette**);
extern AnimalActors* gAnimalActors;
#ifndef AWL_HOST
extern Task* gEraseManager;
#endif
extern Weather* gWeatherAlias;
extern SoundSystem* gSoundManager;
extern MapWorld* gMapWorldAlias;
extern SceneController* gSceneController;
extern EffectManager* gEffectManager;

#ifdef AWL_HOST
void ReleaseEraseManager(EraseManager* manager) {
    if (manager->active) {
        manager->active = false;
        delete manager->projection;
        manager->projection = NULL;
        CloseDisplayTexturePalette(&manager->palette);
        static_cast<ScheduledTask*>(manager)->Unlink();
    }
}
#else
void ReleaseEraseManager(Task* manager) {
    if (Field<bool>(manager, 0x208)) {
        Field<bool>(manager, 0x208) = false;
        delete Field<Polymorphic<0>*>(manager, 0xE0);
        Field<Polymorphic<0>*>(manager, 0xE0) = NULL;
        CloseDisplayTexturePalette(&Field<TexturePalette*>(manager, 0xE4));
        static_cast<ScheduledTask*>(manager)->Unlink();
    }
}
#endif

void* EndEraseFade(EraseFade* fade) {
    if (fade->level > 0) {
#ifdef AWL_HOST
        gEraseManager->projection->End();
#else
        return Field<Method0<0, 0x10, void*>*>(gEraseManager, 0xE0)->Invoke();
#endif
    }
    return fade;
}

s32 UpdateChildScheduleIfDue(ScheduleController* schedule, const GameTime& now) {
    if (now < schedule->nextSeason) {
        return 0;
    }
    SelectSeasonalChildChoices(schedule, now);
    UpdateScheduleEvents(&schedule->state, now);
    return 1;
}
}

void ScheduleController::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(choices, sizeof(choices));
    stream->TransferInt(reinterpret_cast<s32*>(&nextSeason.ticks));
    TransferScheduleEvents(&state, stream);
}

extern "C" {
s32 ResolveEventActorId(s32 actor) {
    if (IsBarnActorId(actor) || IsCoopActorId(actor)) {
        return GetActorIdForAnimal(gAnimalActors, actor);
    }
    return FindStaticActorId(actor, 0);
}

s32 GetMotionRuleVariant(const MotionRule* rule) {
    return Field<const ResidentMotion::Rule*>(rule, 4)->variant;
}

void TrySpawnGroundStepEffect(AnimationPlayer* player, u32 flags) {
    if (gSceneController->currentMode == 1) {
        s32 weather = GetWeatherState(gWeatherAlias);
        if ((flags & 0x2B) && static_cast<u32>(weather - 3) > 2) {
            CreateWorldEffect(gEffectManager, 4, player->position, player->direction, NULL, NULL, 0.0f);
        }
    }
}

s32 PlayGroundStep(AnimationPlayer* player, u8 spawnEffect) {
    u32 flags = GetMapGroundFlags(gMapWorldAlias, player->position);
    if (spawnEffect && gSceneController->currentMode == 1) {
        s32 weather = GetWeatherState(gWeatherAlias);
        if ((flags & 0x2B) && static_cast<u32>(weather - 3) > 2) {
            CreateWorldEffect(gEffectManager, 4, player->position, player->direction, NULL, NULL, 0.0f);
        }
    }
    u16 sound;
    if (flags & 1) {
        sound = 0x123;
    } else if (flags & 2) {
        sound = 0x124;
    } else if (flags & 4) {
        sound = 0x125;
    } else if (flags & 8) {
        sound = 0x126;
    } else if (flags & 0x10) {
        sound = 0x127;
    } else if (flags & 0x20) {
        sound = 0x128;
    } else if (flags & 0x40) {
        sound = 0x129;
    } else {
        sound = 0xFFFF;
    }
    return PlaySoundEffect(gSoundManager, sound, 0);
}

u16 GetMotionCommandMinDuration(const MotionCommand* command) {
    return Field<MotionCommandReader>(command, 0x14).MinDuration();
}

u16 GetMotionCommandMaxDuration(const MotionCommand* command) {
    return Field<MotionCommandReader>(command, 0x14).MaxDuration();
}

u8 GetMotionCommandInterval(const MotionCommand* command) {
    return Field<MotionCommandReader>(command, 0x14).Interval();
}

s32 GetMotionCommandActionId(const MotionCommand* command, s32 kind) {
    return Field<MotionCommandReader>(command, 0x14).ActionId(kind);
}
}

void RecordPlayerSelection::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
#ifdef AWL_HOST
    if (stream->mode == SaveStream::Read) {
        s32 index;
        u8 flag;
        stream->Transfer(&index, sizeof(index));
        stream->Transfer(&flag, sizeof(flag));
        // A missing record is -1. All other indices address the 12-entry catalog.
        if (index < -1 || index >= 12 || flag > 1) return stream->Reject();
        recordIndex = index;
        enabled = flag != 0;
        return;
    }
#endif
    stream->Transfer(&recordIndex, sizeof(recordIndex));
    stream->Transfer(&enabled, sizeof(enabled));
}

void Wind::Manager::Transfer(void* out) {
    speed.Transfer(out);
    direction.Transfer(out);
}

#ifdef AWL_HOST
static bool ValidWindIndices(SaveStream* stream, u32 count) {
    if (stream->mode != SaveStream::Read) return true;
    // Validate both current and target before replacing the live wind state.
    u32 indices[2];
    stream->Peek(indices, sizeof(indices));
    return indices[0] < count && indices[1] < count;
}
#endif

void Wind::Speed::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
#ifdef AWL_HOST
    if (!ValidWindIndices(stream, 4)) return stream->Reject();
#endif
    stream->Transfer(&current, sizeof(current));
    stream->Transfer(&target, sizeof(target));
    stream->Transfer(&begin, sizeof(begin));
    stream->Transfer(&end, sizeof(end));
    stream->Transfer(&interval, sizeof(interval));
}

void Wind::Direction::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
#ifdef AWL_HOST
    if (!ValidWindIndices(stream, 8)) return stream->Reject();
#endif
    stream->Transfer(&current, sizeof(current));
    stream->Transfer(&target, sizeof(target));
    stream->Transfer(&turn, sizeof(turn));
    stream->Transfer(&begin, sizeof(begin));
    stream->Transfer(&end, sizeof(end));
    stream->Transfer(&interval, sizeof(interval));
}
