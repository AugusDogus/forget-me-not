#include "game/Field.h"
#include "game/GameTime.h"

namespace {
struct CatMotion {
    u8 field00[0x200];
    GameTime waitUntil;
};

struct DogMotion {
    u8 field00[0xC0];
    u8* model;
    u8 collider[0x38];
    u8 path[0x54];
    u8 field150[0x20];
    bool feedingCooldown;
};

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
extern void* gRuntimeState;
extern void* gSaveGame;
extern void* gSceneController;
extern GameTime* gClockAlias;

s32 CheckCatVariant0Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant2Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant4Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant5Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant6Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant7Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SetPetMotionState(cat, 1, 2, 5);
    }
    return 0;
}

s32 CheckCatVariant8Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SetPetMotionState(cat, 1, 2, 5);
    }
    return 0;
}

s32 CheckCatVariant9Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant12Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant13Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatVariant14Timeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 CheckCatFeedingTimeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SetPetMotionState(cat, 27, 5, 5);
    }
    return 0;
}

s32 CheckCatVariant5AltTimeout(CatMotion* cat) {
    if (IsGameTimeAtOrBefore(&cat->waitUntil, gClockAlias)) {
        SelectNextCatMotion(cat);
    }
    return 0;
}

s32 FinishDogFeeding(DogMotion* dog) {
    if (!IsCurrentMotionFinished(dog->model + 0x54)) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x68) == 1) {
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
    dog->feedingCooldown = true;
    SetActorPathCollider(dog->path, dog->collider);
    Field<u8>(gSaveGame, 0x299AA) = 0;
    Field<u8>(gRuntimeState, 0x3F5) = 0;
    SelectNextDogMotion(dog);
    return 0;
}

static inline s32 AdvanceDogWander(DogMotion* dog) {
    if (AdvanceActorPath(dog->path, 1) == 1) {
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
    if (!IsCurrentMotionFinished(dog->model + 0x54)) {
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
