#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/Item.h"
#include "dolphin/mtx.h"

namespace {
struct MotionSpawn {
    s32 room;
    Vec position;
    s32 angle;
    u8 variant;
};

struct MotionRecord {
    u8 field00[0x6C];
    u32 minutes, minuteLimit;
    u32 hours, hourLimit;
    bool pending, flag;
    GameTime time;
    u8 variant;
    u32 delay, interval;
    u8 choice;
};

struct PetUpdateTimes {
    u8 field00[0x404];
    GameTime dog, cat;
};

// The caller supplies storage for the returned GameTime.
struct TimeResult {
    u32 ticks;
    const void* vtable;
};

struct FarmWorkSlot {
    const void* vtable;
    void* data;
    void* object;
};

struct FarmWorkPool {
    u32 id;
    u32 modelSize, displaySize;
    u32 groupModelSize, groupDisplaySize;
    u32 count;
    FarmWorkSlot* slots;
    u8* storage;
    u32 stride;
    u8 pool[0x24];
};

}

extern "C" {
void __destroy_new_array(void*, void (*)(FarmWorkSlot*, s16));
void __dla__FPv(void*);
void ApplyDogSpawn(MotionRecord*);
void BeginDogMotion(SimpleMotion*, s32);
void DestroyFarmWorkSlot(FarmWorkSlot*, s16);
void ReleaseRingBufferStorage(void*);
u32 NextRandomWord();
extern MotionSpawn dogMotionLocations[];
extern const ItemInfo itemTableBytes[];
extern const u32 lbl_802971D4[];
extern const u32 lbl_802C8BAC[];
extern u32 lbl_803488F0;
extern u32 lbl_803488F4;
extern u32 lbl_80348920;
extern void* gSaveGame;

static inline s32 OfferedPetFood() {
    if (Field<u8>(gSaveGame, 0x299AA)) {
        return Field<s32>(gSaveGame, 0x29A68);
    }
    return NoItem;
}

static inline void ApplyFoodPreference(s32& liked, s32 id, u8 variant) {
    const ItemInfo& item = itemTableBytes[id];
    switch (static_cast<s32>(variant)) {
    case 0:
        if (item.field12[0]) {
            liked = 1;
        }
        break;
    case 1:
        if (item.field12[1]) {
            liked = 1;
        }
        break;
    case 2:
        if (item.field12[2]) {
            liked = 1;
        }
        break;
    }
}

s32 DoesCatLikeOfferedItem(VariantMotion* cat) {
    s32 liked = 0;
    s32 id = OfferedPetFood();
    if (id >= LastItem + 1) {
        return 0;
    }
    u8 variant = Field<u8>(cat, 0x1FC);
    ApplyFoodPreference(liked, id, variant);
    return liked;
}

TimeResult* GetCatLastUpdateTime(TimeResult* result, const PetUpdateTimes* runtime) {
    result->vtable = lbl_802971D4;
    result->ticks = runtime->cat.ticks;
    return result;
}

void ResetDogMotionForChapter(MotionRecord* record) {
    record->delay = NextRandomWord() % (lbl_803488F0 + 1);
    record->interval = NextRandomWord() % (lbl_803488F4 + 1);
    record->minutes = 0;
    record->minuteLimit = 5;
    ApplyDogSpawn(record);
}

MotionSpawn* GetDogMotionSpawn(s32 index) {
    if (index >= 4) {
        return NULL;
    }
    return &dogMotionLocations[index];
}

s32 DoesDogLikeOfferedItem(SimpleMotion* dog) {
    s32 liked = 0;
    s32 id = OfferedPetFood();
    if (id >= LastItem + 1) {
        return 0;
    }
    u8 variant = Field<u8>(dog, 0x188);
    ApplyFoodPreference(liked, id, variant);
    return liked;
}

TimeResult* GetDogLastUpdateTime(TimeResult* result, const PetUpdateTimes* runtime) {
    result->vtable = lbl_802971D4;
    result->ticks = runtime->dog.ticks;
    return result;
}

void SelectDogPostWalkMotion(SimpleMotion* dog) {
    if (NextRandomWord() % (lbl_80348920 + 1) == 0) {
        BeginDogMotion(dog, 25);
        return;
    }
    BeginDogMotion(dog, 13);
}

void ReleaseFarmWorkPool(FarmWorkPool* self) {
    __destroy_new_array(self->slots, DestroyFarmWorkSlot);
    __dla__FPv(self->storage);
    ReleaseRingBufferStorage(self->pool);
}

FarmWorkSlot* ConstructFarmWorkSlot(FarmWorkSlot* slot) {
    slot->vtable = lbl_802C8BAC;
    return slot;
}
}
