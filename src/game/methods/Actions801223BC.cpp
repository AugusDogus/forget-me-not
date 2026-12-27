#include "dolphin/dvd.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXPixel.h"
#include "game/Camera.h"
#include "game/GameTime.h"
#include "game/OrbitCamera.h"
#include "game/ResourceArchive.h"
#include "game/RoomActors.h"
#include "game/ChildStats.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame DialogueSave;
typedef EventFlags DialogueFlags;
#else
struct DialogueSave {
    u8 prefix[0x11CEC];
    bool playerFlag;
    u8 field11CED[0x27E54 - 0x11CED];
    s32 spouse;
    u8 field27E58[0x29C72 - 0x27E58];
    s16 responseCount;
};

struct DialogueFlags {
    u8 prefix[0x33C];
    PackedArray pendingTopics;
};
#endif

extern "C" {
ResidentSave* FindSavedResident(void*, s32 actor);
u32 GetGameTimeChapter(const GameTime*);
u32 GetGameTimeSeason(const GameTime*);
u32 GetGameTimeDay(const GameTime*);
u32 GetGameTimeHour(const GameTime*);
u32 GetGameTimeMinute(const GameTime*);
u32 ResidentProfileValue(const ResidentSave*, s32 actor);
u32 GetChildRanchingAbilityPercent();
u32 GetChildFarmingAbilityPercent();
u32 GetChildAthleticsAbilityPercent();
u32 GetChildMusicAbilityPercent();
u32 GetChildArtAbilityPercent();
u32 GetChildScholarshipAbilityPercent();
u32 GetChildRanchingInterestPercent();
u32 GetChildFarmingInterestPercent();
u32 GetChildAthleticsInterestPercent();
u32 GetChildMusicInterestPercent();
u32 GetChildArtInterestPercent();
u32 GetChildScholarshipInterestPercent();
bool MatchesEventCalendarMask(u32, s32);
bool CompareEventPropertyValue(s32, u32, u16);
s32 GetEventProperty(s32 property, s32 index);
u32 GetPackedArrayValue(const PackedArray*, u32 index);
#ifndef AWL_HOST
extern DialogueSave* gSaveGame;
#endif
extern GameTime* gClockAlias;

bool HasChildPreferredResident(u32 threshold) {
    for (s32 actor = 2; actor < 39; ++actor) {
        if (actor != gSaveGame->spouse &&
            ResidentProfileValue(FindSavedResident(gSaveGame, 1), actor) >= threshold) {
            return true;
        }
    }
    return false;
}

bool HasHighChildAbility() {
    if (GetChildRanchingAbilityPercent() >= 70 || GetChildFarmingAbilityPercent() >= 70 ||
        GetChildAthleticsAbilityPercent() >= 70 || GetChildMusicAbilityPercent() >= 70 ||
        GetChildArtAbilityPercent() >= 70 || GetChildScholarshipAbilityPercent() >= 70) {
        return true;
    }
    return false;
}

bool HasHighChildInterest() {
    if (GetChildRanchingInterestPercent() >= 75 || GetChildFarmingInterestPercent() >= 75 ||
        GetChildAthleticsInterestPercent() >= 75 || GetChildMusicInterestPercent() >= 75 ||
        GetChildArtInterestPercent() >= 75 || GetChildScholarshipInterestPercent() >= 75) {
        return true;
    }
    return false;
}

bool MatchesDialogueChapterMask(u8 chapters) {
    bool match = false;
    switch (GetGameTimeChapter(gClockAlias)) {
    case 0:
        if ((chapters & 0x20) == 0x20) {
            match = true;
        }
        break;
    case 1:
        if ((chapters & 0x10) == 0x10) {
            match = true;
        }
        break;
    case 2:
        if ((chapters & 0x08) == 0x08) {
            match = true;
        }
        break;
    case 3:
        if ((chapters & 0x04) == 0x04) {
            match = true;
        }
        break;
    case 4:
        if ((chapters & 0x02) == 0x02) {
            match = true;
        }
        break;
    case 5:
        if ((chapters & 0x01) == 0x01) {
            match = true;
        }
        break;
    default:
        match = false;
        break;
    }
    return match;
}

bool MatchesDialogueTimeWindow(u8 startHour, u8 startMinute, u8 endHour, u8 endMinute) {
    bool match = false;
    u8 hour = GetGameTimeHour(gClockAlias);
    u8 minute = GetGameTimeMinute(gClockAlias);
    if (startHour == endHour && startMinute == endMinute) {
        match = true;
    } else if (startHour < endHour || (startHour == endHour && startMinute < endMinute)) {
        if ((hour > startHour || (hour == startHour && minute >= startMinute)) &&
            (hour < endHour || (hour == endHour && minute < endMinute))) {
            match = true;
        }
    } else if ((hour < startHour || (hour == startHour && minute <= startMinute)) &&
               (hour > endHour || (hour == endHour && minute > endMinute))) {
        match = true;
    }
    return match;
}

s32 GetPlayerSkillRemainder(const u16* skill) {
    return *skill % 1000;
}

}

u32 ChildStats::ScholarshipAbility() const {
    return GetChildSkillAbility(this, Scholarship);
}

u32 ChildStats::FarmingInterest() const {
    return GetChildSkillInterest(this, Farming);
}

extern "C" {
u8 HasPendingTopic(const DialogueFlags* flags, s32 index) {
#ifdef AWL_HOST
    return flags->pending.Test(index);
#else
    return static_cast<u8>(GetPackedArrayValue(&flags->pendingTopics, index) != 0);
#endif
}

u8 IsDialogueResponseCountBelow(const s16* count, const s32& limit) {
    return *count < limit;
}

const s16* GetDialogueResponseCounter(const DialogueSave* save) {
#ifdef AWL_HOST
    return &save->dialogueCounter.value;
#else
    return &save->responseCount;
#endif
}

bool MatchesEventSeasonMask(u32 mask) {
    return MatchesEventCalendarMask(mask, GetGameTimeSeason(gClockAlias));
}

bool MatchesEventDayMask(u32 mask) {
    return MatchesEventCalendarMask(mask, GetGameTimeDay(gClockAlias));
}

bool MatchesEventProperty(u32 property, u32 index, u32 comparison, u32 expected) {
    return CompareEventPropertyValue(GetEventProperty(property, index), comparison,
                                     static_cast<u16>(expected));
}

bool MatchesEventPlayerFlagRestriction(u32 ignoreFlag) {
    if (ignoreFlag) {
        return true;
    }
#ifdef AWL_HOST
    return !gSaveGame->player.staminaResting;
#else
    return !gSaveGame->playerFlag;
#endif
}

bool IsWeatherGroupInMask(u32 mask, s32 index) {
    return static_cast<u8>((mask & (1u << index)) != 0);
}
}

struct CameraTask : Task, OrbitCamera {
    Vec up;
    Mtx view;
    u32 drawPriority;
};

extern "C" {
void SetCameraView(Camera*, Mtx);
void RegisterScheduledTask(TaskManager*, Task*, u32 priority);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32 priority);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32 priority);
extern Camera* gCameraAlias;
extern TaskManager* gTasksAlias;

void ActivateCameraTask(CameraTask* self, u32 drawPriority) {
    self->drawPriority = drawPriority;
    if (!self->ScheduledTask::owner) {
        RegisterScheduledTask(gTasksAlias, self, 0xD000);
    }
}

s32 QueueCameraTaskPasses(CameraTask* self) {
    RegisterUpdateTask(*gTasksAlias, self, 3);
    RegisterDrawTask(*gTasksAlias, self, self->drawPriority);
    return 0;
}

s32 ApplyCameraTaskView(CameraTask* self) {
    SetCameraView(gCameraAlias, self->view);
    return 0;
}
}

struct DiscStream {
    DVDFileInfo files[2];
    DVDCommandBlock status;
    DVDCommandBlock cancel;
    u32 nextPoll;
    bool playing;
};

struct SoundStudio;
struct SoundArchives;
struct SoundControl;

struct SoundManager : Task {
    SoundStudio* studio;
    SoundArchives* archives;
    SoundControl* voices;
    ResourceArchive archive;
};

extern "C" {
void AISetStreamPlayState(u32);
u32 GetFrameClockMilliseconds();
bool LoadResourceArchive(ResourceArchive*, const char*);

bool LoadStreamHeaderArchive(SoundManager* self) {
    return LoadResourceArchive(&self->archive, "sound/StreamHeader.arc");
}

void OnDiscStreamPrepared(s32 result, DVDFileInfo* file) {
    DiscStream* stream = static_cast<DiscStream*>(file->cb.userData);
    if (result == 0) {
        stream->playing = true;
        stream->nextPoll = GetFrameClockMilliseconds() + 1000;
        AISetStreamPlayState(1);
        return;
    }
    stream->playing = false;
}

void OnDiscStreamStatus(s32 status, DVDCommandBlock* command) {
    DiscStream* stream = static_cast<DiscStream*>(command->userData);
    stream->playing = static_cast<u8>(status) != 0;
}
}

struct SoundListener;
struct SoundVoice;

struct EffectVoice : ListNode<EffectVoice> {
    u16 effect;
    u32 id;
    u32* output;
};

struct EmitterVoice : EffectVoice {};

extern "C" {
s32 PlaySoundSequenceWithVolume(SoundManager*, u16 song, s32 volume, u8 active, u32* output);
s32 StartBufferedSoundStream(SoundManager*, s32 index, s32 size, s32, u32* output, void** buffers);
u32 FindSoundSequenceVolumeGroup(u16 song);
bool StartSoundEffectVoice(EffectVoice*, u8 volume, u8 pan, u8 studio);
u8 ReleaseSoundEffectVoice(SoundVoice*);
u32* StopSongSequence(SoundVoice*);
bool StartSoundEmitter(EmitterVoice*, const Vec*, u8 maxVolume, u8 minVolume, f32 distance);
void ConfigureSoundListener(SoundListener*, f32 frontSurround, f32 backSurround);
void ResetSoundListener(SoundListener*);
u8 UpdateSoundListener(SoundListener*);
EffectVoice* CreateSoundEffectVoice(SoundControl*, u16 effect, u32* output);
SoundVoice* FindNextSoundEffectVoice(SoundControl*, u16 effect, SoundVoice* after);
SoundVoice* FindNextSongSequence(SoundControl*, u16 song, SoundVoice* after);
EmitterVoice* CreateEmitterVoice(SoundControl*, u16 effect, u32* output);
SoundListener* GetSoundListener(SoundControl*);

s32 UpdateSoundManagerListener(SoundManager* self) {
    UpdateSoundListener(GetSoundListener(self->voices));
    return 0;
}

s32 PlaySoundEffect(SoundManager* self, u16 effect, u32* output) {
    EffectVoice* voice = CreateSoundEffectVoice(self->voices, effect, output);
    if (!voice) {
        return -1;
    }
    StartSoundEffectVoice(voice, 0xFF, 0xFF, 0);
    return voice->id;
}

s32 PlaySoundSequence(SoundManager* self, u16 song, u8 active, u32* output) {
    return PlaySoundSequenceWithVolume(self, song, FindSoundSequenceVolumeGroup(song), active, output);
}

s32 PlaySoundStream(SoundManager* self, s32 index, s32 size, u32* output, void** buffers) {
    return StartBufferedSoundStream(self, index, size, 3, output, buffers);
}

s32 PlayPositionalSoundEffect(SoundManager* self, u16 effect, const Vec* position, u8 maxVolume,
                              u8 minVolume, u32* output, f32 distance) {
    EmitterVoice* voice = CreateEmitterVoice(self->voices, effect, output);
    if (!voice) {
        return -1;
    }
    StartSoundEmitter(voice, position, maxVolume, minVolume, distance);
    return voice->id;
}

u8 StopMatchingSoundEffect(SoundManager* self, u16 effect, SoundVoice* after) {
    SoundVoice* voice = FindNextSoundEffectVoice(self->voices, effect, after);
    if (voice) {
        return ReleaseSoundEffectVoice(voice);
    }
    return 1;
}

s32 StopMatchingSoundSequence(SoundManager* self, u16 song, SoundVoice* after) {
    SoundVoice* voice = FindNextSongSequence(self->voices, song, after);
    if (voice) {
        StopSongSequence(voice);
    }
    return 1;
}

void RegisterSceneSoundListener(SoundManager* self, f32 frontSurround, f32 backSurround) {
    ConfigureSoundListener(GetSoundListener(self->voices), frontSurround, backSurround);
}

void ResetSceneSoundListener(SoundManager* self) {
    ResetSoundListener(GetSoundListener(self->voices));
}
}

struct ShadowManager;
#ifdef AWL_HOST
#include "game/ResidentSlot.h"
typedef ResidentResources ActorSkin;
typedef ActorModelDraw ShadowDraw;
#else
struct ActorSkin;

struct ShadowDraw : DrawTask {
    ActorSkin* skin;
};

struct ActorSkin {
    u8 prefix[0x28];
    ShadowDraw draw;
};
#endif

extern "C" {
void QueueActorShadowDraw(ShadowDraw*, ActorSkin*);
extern const Vec* shadowBoundsPoints;
extern u32 shadowBoundsPointCount;
extern s32 shadowBoundsInWorldSpace;
extern bool shadowManagerInitialized;
extern bool shadowFogEnabled;
extern f32 shadowFogStart;
extern f32 shadowFogEnd;

void SetShadowWorldBounds(ShadowManager*, const Vec* points, u32 count) {
    shadowBoundsPoints = points;
    shadowBoundsPointCount = count;
    shadowBoundsInWorldSpace = 1;
}

void EnableShadowFog(ShadowManager*, f32 start, f32 end) {
    shadowFogStart = start;
    shadowFogEnabled = true;
    shadowFogEnd = end;
}

s32 EnableShadowAlphaBlending() {
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    return 0;
}

void RegisterActorShadowDraw(ActorSkin* skin) {
    if (shadowManagerInitialized) {
        QueueActorShadowDraw(&skin->draw, skin);
    }
}
}
