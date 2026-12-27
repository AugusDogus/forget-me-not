#include "game/Field.h"
#include "game/GameTime.h"

#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#endif

namespace {
#ifdef AWL_HOST
typedef PetController CatMotion;
typedef MotionActor DogMotion;
#else
struct CatMotion {
    u8 field00[0x200];
    GameTime time;
};

struct DogMotion {
    u8 field00[0xC0];
    u8* model;
    u8 collider[0x38];
    u8 path[0x54];
    u8 field150[0x20];
    bool pending;
};
#endif

}

extern "C" {
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
void SetPetMotionState(CatMotion*, s32, u32, u32);
u8 AdvanceActorPath(void*, u8);
void SetActorPathCollider(void*, void*);
void SelectNextCatMotion(CatMotion*);
void ResetDogFeedingTimer(DogMotion*);
void ShowDogAffinityReaction(DogMotion*, s32, f32);
u8 DoesDogLikeOfferedItem(DogMotion*);
void SelectNextDogMotion(DogMotion*);
void SelectDogPostWalkMotion(DogMotion*);
u8 IsCurrentMotionFinished(const void*);
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
extern void* gSceneController;
#endif
extern GameTime* gClockAlias;

s32 CheckCatVariant0Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant2Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant4Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant5Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant6Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant7Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SetPetMotionState(cat, 1, 2, 5);
    }
    return 0;
}

s32 CheckCatVariant8Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SetPetMotionState(cat, 1, 2, 5);
    }
    return 0;
}

s32 CheckCatVariant9Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant12Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant13Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant14Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatFeedingTimeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SetPetMotionState(cat, 27, 5, 5);
    }
    return 0;
}

s32 CheckCatVariant5AltTimeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->time, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 FinishDogFeeding(DogMotion* dog) {
#ifdef AWL_HOST
    if (!IsCurrentMotionFinished(&dog->model->playback)) {
#else
    if (!IsCurrentMotionFinished(dog->model + 0x54)) {
#endif
        return 0;
    }
#ifdef AWL_HOST
    if (gSceneController->currentMode == 1) {
#else
    if (Field<s32>(gSceneController, 0x68) == 1) {
#endif
        u8 liked = DoesDogLikeOfferedItem(dog);
        switch (static_cast<s32>(liked)) {
        default:
            ShowDogAffinityReaction(dog, 0, 0.0f);
            break;
        case 0:
            ShowDogAffinityReaction(dog, 1, 0.0f);
            break;
        case 1:
            ShowDogAffinityReaction(dog, 0, 0.0f);
            break;
        }
    }
    ResetDogFeedingTimer(dog);
    dog->pending = true;
#ifdef AWL_HOST
    dog->pose.collider = &dog->collider;
    gSaveGame->petFoodAvailable = false;
    gRuntimeState->field3F5 = false;
#else
    SetActorPathCollider(dog->path, dog->collider);
    Field<u8>(gSaveGame, 0x299AA) = 0;
    Field<u8>(gRuntimeState, 0x3F5) = 0;
#endif
    SelectNextDogMotion(dog);
    return 0;
}

static inline s32 AdvanceDogWander(DogMotion* dog) {
#ifdef AWL_HOST
    if (AdvanceActorPath(&dog->pose, 1)) {
#else
    if (AdvanceActorPath(dog->path, 1) == 1) {
#endif
        return 0;
    }
    SelectDogPostWalkMotion(dog);
    return 0;
}

s32 AdvanceDogWanderMotion1(DogMotion* dog) {
    return AdvanceDogWander(dog);
}

s32 AdvanceDogWanderMotion7(DogMotion* dog) {
    return AdvanceDogWander(dog);
}

s32 AdvanceDogWanderMotion8(DogMotion* dog) {
    return AdvanceDogWander(dog);
}

static inline s32 FinishDogMotion(DogMotion* dog) {
#ifdef AWL_HOST
    if (!IsCurrentMotionFinished(&dog->model->playback)) {
#else
    if (!IsCurrentMotionFinished(dog->model + 0x54)) {
#endif
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 FinishDogMotion14(DogMotion* dog) {
    return FinishDogMotion(dog);
}

s32 FinishDogMotion16(DogMotion* dog) {
    return FinishDogMotion(dog);
}

s32 FinishDogMotion17(DogMotion* dog) {
    return FinishDogMotion(dog);
}

s32 FinishDogMotion19(DogMotion* dog) {
    return FinishDogMotion(dog);
}

s32 FinishDogMotion20(DogMotion* dog) {
    return FinishDogMotion(dog);
}

s32 FinishDogFacingReaction(DogMotion* dog) {
    return FinishDogMotion(dog);
}

s32 TickDogMotion18(DogMotion* dog) {
    return FinishDogMotion(dog);
}
}
