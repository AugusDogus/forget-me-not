#include "game/Barn.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/Task.h"

struct AnimalOrderFlags {
    u8 prefix[0x207C];
    PriorityMask flags;
};

struct AnimalDelivery {
    u8 prefix[0x370];
    s32 current;
};

extern "C" {
extern u8* gRuntimeState;
extern void* gAnimalActors;
extern void* gEventManager;
extern u8* gSaveGame;
extern s32 lbl_80348488;
extern s32 lbl_8034848C;
extern s32 lbl_80348490;
extern s32 lbl_80348494;
s32 GetAnimalIdForActor(void*, s32);
s32 SpawnBirdActor(void*, s32, s32, s32, s32);
s32 SpawnLivestockActor(void*, s32);
s32 GetLivestockKindFromOrderIndex(s32);
s32 GetPoultryVariantFromOrderKind(s32);
bool IsLivestockOrderKind(s32);

static inline u8* ActiveOrder() {
    AnimalOrderFlags* save = reinterpret_cast<AnimalOrderFlags*>(gSaveGame + 0x10000);
    if (Field<s32>(gEventManager, 0x4574) != 2 && !save->flags.Get(0x37) && !save->flags.Get(0x39)) {
        return gRuntimeState + 0x6C;
    }
    return gSaveGame + 0x11568;
}

static inline s32 RollValue(s32 low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline s32 ChooseColor() {
    s32 roll = RollValue(lbl_80348488, lbl_8034848C);
    if (roll < 3000) {
        return 0;
    } else if (roll < 6000) {
        return 1;
    } else {
        return 2;
    }
}

static inline s32 CreateAnimal(s32 kind) {
    ActiveOrder();
    u8* animals = &Field<u8>(gAnimalActors, 0);
    s32 actor;
    if (IsLivestockOrderKind(kind)) {
        actor = SpawnLivestockActor(animals, GetLivestockKindFromOrderIndex(kind));
    } else {
        s32 color = ChooseColor();
        s32 variant = RollValue(lbl_80348490, lbl_80348494) <= 5000 ? 1 : 0;
        actor = SpawnBirdActor(animals, GetPoultryVariantFromOrderKind(kind), variant, -1, color);
    }
    s32 id = GetAnimalIdForActor(animals, actor);
    if (IsLivestockOrderKind(kind)) {
        Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
        u32 slot = barn.Find(0x43);
        if (slot != 0xFFFFFFFF) {
            barn.Remove(0x43);
            barn.Assign(slot, id);
        } else {
            slot = barn.Find(0x44);
            if (slot != 0xFFFFFFFF) {
                barn.Remove(0x44);
                barn.Assign(slot, id);
            }
        }
    }
    return id;
}

bool TryDeliverOrderedAnimal(AnimalDelivery* self) {
    AnimalOrderFlags* save = reinterpret_cast<AnimalOrderFlags*>(gSaveGame + 0x10000);
    u8* order = ActiveOrder();
    if (save->flags.Get(0x36) && self->current == -1) {
        self->current = CreateAnimal(order[0x2F2]);
        if (self->current != -1) {
            save->flags[0x36].value = 0;
            return true;
        }
    }
    return false;
}

bool TryDeliverDeferredAnimal(AnimalDelivery* self) {
    AnimalOrderFlags* save = reinterpret_cast<AnimalOrderFlags*>(gSaveGame + 0x10000);
    u8* order = ActiveOrder();
    bool pending = false;
    bool first = true;
    if (save->flags.Get(0x37)) {
        pending = true;
        first = true;
    } else if (save->flags.Get(0x42)) {
        pending = true;
        first = false;
    }
    if (pending) {
        self->current = CreateAnimal(order[0x2F2]);
        if (self->current != -1) {
            if (first) {
                save->flags[0x37].value = 0;
            } else {
                save->flags[0x42].value = 0;
            }
            return true;
        }
    }
    return false;
}
}
