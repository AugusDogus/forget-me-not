#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/PetController.h"
#include "game/ResidentSlot.h"
#include "game/RuntimeState.h"
#include "sdk/pets.h"
#endif
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "game/states/SimpleMotionStates.h"
#include "game/states/VariantMotionStates.h"

struct ActorModel;
#ifdef AWL_HOST
typedef MotionPose ActorPath;
#else
struct ActorPath;
#endif
#ifdef AWL_HOST
#include "sdk/farm_work.h"
#else
struct FarmWorkPool;

struct FarmWorkSlot {
    virtual ~FarmWorkSlot();
    FarmWorkPool* owner;
    u8* storage;
};

struct FarmWorkPool {
    u32 id;
    u32 modelSize;
    u32 displaySize;
    u32 groupModelSize;
    u32 groupDisplaySize;
    u32 count;
    FarmWorkSlot* slots;
    u8* storage;
    u32 stride;
    u8 pool[0x24];
};
#endif

extern "C" {
s32 GetWeatherState(const Weather*);
void LoadDogModel(s32);
void LoadDogPalettes(s32);
void ReleaseAllDogModels();
void ReleaseAllDogPalettes();
void DrawActorDisplay(void*);
s32 AdvancePetMotionState(VariantMotionStates*);
void SetPetMotionState(VariantMotion*, s32, u32, u32);
bool AdvanceActorPath(ActorPath*, u8);
void SelectNextCatMotion(VariantMotion*);
s32 EnterNextDogMotionState(SimpleMotionStates*);
void BeginTimedDogMotion(SimpleMotion*, s32, u32, u32);
void SelectNextDogMotion(SimpleMotion*);
void BindFarmWorkSlot(FarmWorkSlot*, FarmWorkPool*, u8*);
#ifndef AWL_HOST
bool FreeRingBufferSlot(void*, u8*);
#endif
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern Weather* gWeatherAlias;

bool CanCatCheckNearbyActors(const VariantMotionStates* cat) {
    s32 state = cat->state;
    if (state == 33 || static_cast<u32>(state - 3) <= 8 ||
        static_cast<u32>(state - 17) <= 13 || state == 31) {
        return false;
    }
    return true;
}

s32 CheckCatFoodAvailability(VariantMotion* cat, StateEvent*) {
#ifdef AWL_HOST
    if (!gRuntimeState->field3F5) {
#else
    if (!Field<bool>(gRuntimeState, 0x3F5)) {
#endif
        return 0;
    }
    if (gSaveGame->petFoodAvailable == 1) {
        return 0;
    }
    SelectNextCatMotion(cat);
    return 0;
}

s32 TickCatFeedingDelay(VariantMotion* cat, StateEvent*) {
    if (++cat->frames < 45) {
        return 0;
    }
    SetPetMotionState(cat, 27, 5, 5);
    return 0;
}

s32 CheckCatCarryLimit(VariantMotion* cat, StateEvent*) {
#ifdef AWL_HOST
    u32 counter = cat->timer;
    u32 limit = cat->interval;
#else
    u32 counter = Field<u32>(cat, 0x1EC);
    u32 limit = Field<u32>(cat, 0x1F0);
#endif
    if (counter < limit) {
        return 0;
    }
    SetPetMotionState(cat, 28, 5, 5);
    return 0;
}

void* PrepareCatPickup(VariantMotion* cat, s32) {
#ifdef AWL_HOST
    AwlSetCarriedPetModel(cat->model->resources.model);
#else
    Field<ActorModel*>(gRuntimeState, 0x3EC) = Field<ActorModel*>(cat->model, 0x14);
#endif
    cat->CollisionEnabled() = false;
    void* display = cat->model;
#ifdef AWL_HOST
    cat->model->locked = true;
#else
    Field<bool>(display, 0x15C) = true;
#endif
    return display;
}

s32 FinishCatPutDown(VariantMotion* cat, StateEvent*) {
    if (++cat->frames < 12) {
        return 0;
    }
    SetPetMotionState(cat, 1, 1, 2);
#ifdef AWL_HOST
    cat->model->locked = false;
#else
    Field<bool>(cat->model, 0x15C) = false;
#endif
    return 0;
}

s32 CheckCatLanding(VariantMotionStates* cat, StateEvent*) {
#ifdef AWL_HOST
    if (!cat->arc.active) {
#else
    if (!Field<bool>(cat, 0x168)) {
#endif
        return 0;
    }
    AdvancePetMotionState(cat);
    return 0;
}

static inline s32 SavedDogId() {
    return gSaveGame->dogId;
}

bool HasSavedDog() {
    s32 id = SavedDogId();
    if (id != 39 && id != 40) {
        return false;
    }
    return true;
}

void LoadSavedDogResources() {
    s32 id = SavedDogId();
    if (id == 39 || id == 40) {
        LoadDogModel(id);
        LoadDogPalettes(id);
    }
}

void ReleaseSavedDogResources() {
    s32 id = SavedDogId();
    if (id == 39 || id == 40) {
        ReleaseAllDogPalettes();
        ReleaseAllDogModels();
    }
}

s32 DrawDogActor(SimpleMotion* dog) {
    DrawActorDisplay(dog->model);
    return 0;
}

bool DoesDogMotionBlockReactions(const SimpleMotionStates* dog) {
    s32 state = dog->state;
    if (state == 27 || state == 5 || static_cast<u32>(state - 28) <= 9 ||
        static_cast<u32>(state - 17) <= 7 || static_cast<u32>(state - 39) <= 2 || state == 38) {
        return true;
    }
    return false;
}

void BeginHiddenDogMotion(SimpleMotion* dog) {
    BeginTimedDogMotion(dog, 1, 1, 1);
}

bool CanInteractWithDog(const SimpleMotionStates* dog) {
    s32 state = dog->state;
    if (state == 37 || static_cast<u32>(state - 34) <= 2 ||
        static_cast<u32>(state - 39) <= 1 || state == 41) {
        return false;
    }
    return true;
}

s32 CheckDogFoodAvailability(SimpleMotion* dog, StateEvent*) {
#ifdef AWL_HOST
    if (!gRuntimeState->field3F5) {
#else
    if (!Field<bool>(gRuntimeState, 0x3F5)) {
#endif
        return 0;
    }
    if (gSaveGame->petFoodAvailable == 1) {
        return 0;
    }
    SelectNextDogMotion(dog);
    return 0;
}

s32 BeginCarriedDogState(SimpleMotion* dog, StateEvent*) {
    BeginTimedDogMotion(dog, 17, 10, 10);
    return 0;
}

s32 AdvanceDogRunToRestArea(SimpleMotion* dog, StateEvent*) {
#ifdef AWL_HOST
    AdvanceActorPath(&dog->pose, 0);
#else
    AdvanceActorPath(&Field<ActorPath>(dog, 0xFC), 0);
#endif
    return 0;
}

s32 AdvanceDogWalkToRestSpot(SimpleMotion* dog, StateEvent*) {
#ifdef AWL_HOST
    AdvanceActorPath(&dog->pose, 0);
#else
    AdvanceActorPath(&Field<ActorPath>(dog, 0xFC), 0);
#endif
    return 0;
}

s32 AdvanceDogWalkFromRestSpot(SimpleMotion* dog, StateEvent*) {
#ifdef AWL_HOST
    AdvanceActorPath(&dog->pose, 0);
#else
    AdvanceActorPath(&Field<ActorPath>(dog, 0xFC), 0);
#endif
    return 0;
}

s32 FinishDogJumpOnLanding(SimpleMotionStates* dog, StateEvent*) {
#ifdef AWL_HOST
    if (!dog->jumpMotion.active) {
#else
    if (!Field<bool>(dog, 0x1F4)) {
#endif
        return 0;
    }
    EnterNextDogMotionState(dog);
    return 0;
}

bool IsBadWeatherForDog(const SimpleMotion*) {
    s32 weather = GetWeatherState(gWeatherAlias);
    if (weather == 5 || weather == 3 || weather == 4) {
        return true;
    }
    return false;
}

FarmWorkSlot* PrepareFarmWorkSlot(FarmWorkPool* pool, u32 index) {
    FarmWorkSlot* slot = &pool->slots[index];
    BindFarmWorkSlot(slot, pool, pool->storage + pool->stride * index);
    return slot;
}

void ReleaseFarmWorkVertexBuffer(FarmWorkSlot* slot, u8** buffer) {
    if (*buffer) {
#ifdef AWL_HOST
        FreeRingBufferSlot(&slot->owner->pool, *buffer);
#else
        FreeRingBufferSlot(slot->owner->pool, *buffer);
#endif
        *buffer = NULL;
    }
}
}
