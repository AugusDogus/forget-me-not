#include "game/Field.h"
#include "game/DogMotionRecord.h"
#include "game/ResidentSlot.h"
#include "game/SaveDataManager.h"

#ifdef AWL_HOST
#include "game/PetController.h"
#include "game/MotionActor.h"
#include "game/FishingTask.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/save.h"
#endif

namespace {
#ifdef AWL_HOST
typedef PetController CatMotion;
#else
struct CatMotion {
    u8 field00[0xC0];
    ResidentSlot* model;
    u8 collision[0x38];
    u8 saved;
    u8 fieldFD[0x174 - 0xFD];
    u32 frames;
    u8 field178[0x10];
    MotionPose status;
    u8 field1DC[0x1FD - 0x1DC];
    bool expired;
    bool field1FE;
    GameTime time;
};
#endif

#ifdef AWL_HOST
typedef MotionActor DogMotion;
#else
struct DogMotion {
    u8 field00[0x174];
    GameTime time;
};

struct FishingTask {
    u8 field00[0xC0];
    StoredResidentSlot actor;
    u8 field240[0x30];
    u32 fishIndex;
    u32 modelIndex;
};
#endif

}

extern "C" {
u8 IsGameTimeAfter(const GameTime*, const GameTime*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
void* LoadFishModelResources(s32);
void ReleaseFishModelResources();
void LoadStoredResidentSlot(StoredResidentSlot*, s32, s32);
void SetPetMotionState(CatMotion*, s32, u32, u32);
void ShowPetReaction(CatMotion*, s32, f32);
void StartPetFeedingCooldown(CatMotion*);
#ifdef AWL_HOST
u8 AdvanceActorPath(PetPose*, u8);
#else
u8 AdvanceActorPath(MotionPose*, u8);
#endif
u8 DoesCatLikeOfferedItem(CatMotion*);
void SelectNextCatMotion(CatMotion*);
void RestoreDogMotion(DogMotion*);
void SaveDogMotion(DogMotion*);
void SelectNextDogMotion(DogMotion*);
u8 IsCurrentMotionFinished(const void*);
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
extern void* gSceneController;
#endif
extern GameTime* gClockAlias;

s32 AdvanceCatWander(CatMotion* cat) {
    if (!AdvanceActorPath(&cat->status, cat->saved)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatWanderEnd(CatMotion* cat) {
#ifdef AWL_HOST
    if (cat->Arrived() || IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
#else
    if (cat->status.arrived || IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
#endif
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 AdvanceFastCatWander(CatMotion* cat) {
    if (!AdvanceActorPath(&cat->status, cat->saved)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckFastCatWanderEnd(CatMotion* cat) {
#ifdef AWL_HOST
    if (cat->Arrived() || IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
#else
    if (cat->status.arrived || IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
#endif
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 AdvanceCatRetreat(CatMotion* cat) {
    if (!AdvanceActorPath(&cat->status, cat->saved)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatRetreatEnd(CatMotion* cat) {
#ifdef AWL_HOST
    if (cat->Arrived() || IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
#else
    if (cat->status.arrived || IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
#endif
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 AdvanceDelayedCatWalk(CatMotion* cat) {
    if (cat->frames == 1) {
        if (!AdvanceActorPath(&cat->status, cat->saved)) {
            SelectNextCatMotion(cat);
        }
    }
    return 0;
}

s32 FinishCatTargetReaction(CatMotion* cat) {
    if (!IsCurrentMotionFinished(&cat->model->playback)) {
        return 0;
    }
    SetPetMotionState(cat, 13, 10, 10);
    cat->field1FE = true;
    return 0;
}

s32 FinishCatFeeding(CatMotion* cat) {
    if (!IsCurrentMotionFinished(&cat->model->playback)) {
        return 0;
    }
#ifdef AWL_HOST
    if (gSceneController->currentMode == 1) {
#else
    if (Field<s32>(gSceneController, 0x68) == 1) {
#endif
        u8 liked = DoesCatLikeOfferedItem(cat);
        switch (static_cast<s32>(liked)) {
        default:
            ShowPetReaction(cat, 0, 0.0f);
            break;
        case 0:
            ShowPetReaction(cat, 1, 0.0f);
            break;
        case 1:
            ShowPetReaction(cat, 0, 0.0f);
            break;
        }
    }
    StartPetFeedingCooldown(cat);
    cat->expired = true;
#ifdef AWL_HOST
    gSaveGame->petFoodAvailable = false;
    gRuntimeState->field3F5 = false;
#else
    Field<u8>(gSaveGame, 0x299AA) = 0;
    Field<u8>(gRuntimeState, 0x3F5) = 0;
#endif
    SelectNextCatMotion(cat);
    return 0;
}

void TransferDogMotionRecord(DogMotionRecord* record, SaveStream* stream) {
    if (stream->mode == SaveStream::Write) {
#ifdef AWL_HOST
        MotionActor* dog = gRuntimeState->field3FC;
#else
        DogMotion* dog = Field<DogMotion*>(gRuntimeState, 0x3FC);
#endif
        if (dog) {
            SaveDogMotion(dog);
        }
    }

    stream->Transfer(&record->pose.room, sizeof(record->pose.room));
    stream->Transfer(&record->pose.position, sizeof(record->pose.position));
    stream->Transfer(&record->pose.direction, sizeof(record->pose.direction));
    stream->Transfer(&record->pose.targetRoom, sizeof(record->pose.targetRoom));
    stream->Transfer(&record->pose.target, sizeof(record->pose.target));
    stream->Transfer(&record->pose.targetDirection, sizeof(record->pose.targetDirection));
    stream->Transfer(&record->pose.speed, sizeof(record->pose.speed));
    stream->Transfer(&record->pose.arrived, sizeof(record->pose.arrived));
    stream->Transfer(&record->pose.aligned, sizeof(record->pose.aligned));
    stream->Transfer(&record->pose.heading, sizeof(record->pose.heading));
    stream->Transfer(&record->pose.targetHeading, sizeof(record->pose.targetHeading));
    stream->Transfer(&record->pose.tracking, sizeof(record->pose.tracking));
    stream->Transfer(&record->pose.trackedId, sizeof(record->pose.trackedId));
    // The save format repeats the end of the pose and the following counters.
#ifdef AWL_HOST
    // Preserve the repeated console fields without saving or replacing the live collider.
    struct PoseTail {
        u32 collider;
        s32 heading, targetHeading, tracking, trackedId;
        u32 hidden;
        s32 state, previous;
        u32 level, minutes, minuteLimit, hours, hourLimit;
    };
    PoseTail tail = {0, record->pose.heading, record->pose.targetHeading, record->pose.tracking,
                     record->pose.trackedId, record->hidden, record->state, record->previous,
                     record->level, record->minutes, record->minuteLimit, record->hours,
                     record->hourLimit};
    _Static_assert(sizeof(PoseTail) == 0x34, "Dog pose transfer size");
    stream->Transfer(&tail, sizeof(tail));
    if (stream->mode == SaveStream::Read) {
        record->pose.heading = tail.heading;
        record->pose.targetHeading = tail.targetHeading;
        record->pose.tracking = tail.tracking;
        record->pose.trackedId = tail.trackedId;
    }
#else
    stream->Transfer(&record->pose.collider, 0x34);
#endif
    stream->Transfer(&record->hidden, sizeof(record->hidden));
    stream->Transfer(&record->state, sizeof(record->state));
    stream->Transfer(&record->previous, sizeof(record->previous));
    stream->Transfer(&record->level, sizeof(record->level));
    stream->Transfer(&record->minutes, sizeof(record->minutes));
    stream->Transfer(&record->minuteLimit, sizeof(record->minuteLimit));
    stream->Transfer(&record->hours, sizeof(record->hours));
    stream->Transfer(&record->hourLimit, sizeof(record->hourLimit));
    stream->Transfer(&record->pending, sizeof(record->pending));
    stream->Transfer(&record->flag, sizeof(record->flag));
#ifdef AWL_HOST
    AwlTransferGameTime(stream, record->time);
#else
    stream->Transfer(&record->time, sizeof(record->time));
#endif
    stream->Transfer(&record->variant, sizeof(record->variant));
    stream->Transfer(&record->delay, sizeof(record->delay));
    stream->Transfer(&record->interval, sizeof(record->interval));
    stream->Transfer(&record->choice, sizeof(record->choice));

    if (stream->mode == SaveStream::Read) {
#ifdef AWL_HOST
        MotionActor* dog = gRuntimeState->field3FC;
#else
        DogMotion* dog = Field<DogMotion*>(gRuntimeState, 0x3FC);
#endif
        if (dog) {
            RestoreDogMotion(dog);
        }
    }
}

s32 CheckDogMotion0Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion2Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion4Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion5Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion6Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion9Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion10Timeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 CheckDogMotion2AltTimeout(DogMotion* dog) {
    if (IsGameTimeAfter(&dog->time, gClockAlias)) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

void LoadFishingCatchModel(FishingTask* task, u32 fishIndex) {
    u32 modelIndex = fishIndex;
    task->fishIndex = fishIndex;
    switch (task->fishIndex) {
    case 0:
    case 1:
        modelIndex = 0;
        break;
    case 2:
    case 3:
        modelIndex = 1;
        break;
    case 4:
    case 5:
        modelIndex = 2;
        break;
    case 6:
    case 7:
        modelIndex = 3;
        break;
    case 8:
    case 9:
        modelIndex = 4;
        break;
    case 10:
    case 11:
        modelIndex = 5;
        break;
    case 12:
    case 13:
        modelIndex = 6;
        break;
    case 14:
    case 15:
        modelIndex = 7;
        break;
    }
    task->modelIndex = modelIndex;
    ReleaseFishModelResources();
    task->actor.Release();
    LoadFishModelResources(task->modelIndex);
    LoadStoredResidentSlot(&task->actor, task->modelIndex, task->fishIndex);
}
}
