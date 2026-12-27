#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/OrderManager.h"
#include "game/Random.h"
#include "game/SaveGame.h"

extern "C" {
extern s32 lbl_80348498;
extern s32 lbl_8034849C;
AnimalRecord* FindCowRecordById(AnimalData*, s32);
void StartOrderedCowPregnancy(Livestock*);

static void FulfillBreeding(u32 flag) {
    EventBits<16>& story = gSaveGame->eventFlags.story;
    if (!story.Test(flag)) return;
    const Service& order = ActiveFarmOrder().orders.data.service;
    AnimalData* animals = &gSaveGame->animals;
    Livestock* cow = static_cast<Livestock*>(FindCowRecordById(animals, order.slot));
    if (!cow) return;
    if (order.partner == -1) {
        s32 kind = cow->kind;
        if (kind == 1 || kind == 7 || kind == 13 || kind == 19) --kind;
        cow->field1A8 = kind;
        cow->field1A4 = lbl_80348498 + NextRandom() % (lbl_8034849C - lbl_80348498 + 1);
    } else {
        Livestock* partner = static_cast<Livestock*>(FindCowRecordById(animals, order.partner));
        if (!partner) return;
        cow->field1A8 = partner->kind;
        cow->field1A4 = partner->disposition;
    }
    StartOrderedCowPregnancy(cow);
    story.Set(flag, false);
}

void FulfillBreedingOrder(void*) {
    FulfillBreeding(0x38);
}

void FulfillDeferredBreedingOrder(void*) {
    FulfillBreeding(gSaveGame->eventFlags.story.Test(0x39) ? 0x39 : 0x43);
}
}
#else
#include "game/Field.h"
#include "game/Random.h"
#include "game/Task.h"

struct AnimalOrderFlags {
    u8 prefix[0x207C];
    PriorityMask flags;
};

struct BreedingOrder {
    u8 prefix[0x2F0];
    s8 animal;
    s8 partner;
};

struct BreedingRecord {
    s32 kind;
    u8 reserved04[0x68];
    s32 disposition;
    u8 reserved70[0x134];
    s32 partnerDisposition;
    s32 partnerKind;
};

extern "C" {
extern u8* gRuntimeState;
extern void* gEventManager;
extern u8* gSaveGame;
extern s32 lbl_80348498;
extern s32 lbl_8034849C;
BreedingRecord* FindCowRecordById(void*, s32);
void StartOrderedCowPregnancy(BreedingRecord*);

static inline const BreedingOrder& ActiveOrder(AnimalOrderFlags* save) {
    if (Field<s32>(gEventManager, 0x4574) != 2 && !save->flags.Get(0x37) && !save->flags.Get(0x39)) {
        return Field<BreedingOrder>(gRuntimeState, 0x6C);
    }
    return Field<BreedingOrder>(gSaveGame, 0x11568);
}

static inline s32 RollDisposition(s32 low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline bool Breed(s32 animalId, s32 partnerId) {
    u8* records = gSaveGame + 0x27E60;
    s32 kind;
    s32 disposition;
#ifndef __MWERKS__
    // The order validator assumes the selected animal exists. Reject stale orders here.
    if (!FindCowRecordById(records, animalId)) {
        return false;
    }
#endif
    if (partnerId == -1) {
        kind = FindCowRecordById(records, animalId)->kind;
        switch (kind) {
        case 1:
            kind = 0;
            break;
        case 7:
            kind = 6;
            break;
        case 13:
            kind = 12;
            break;
        case 19:
            kind = 18;
            break;
        }
        disposition = RollDisposition(lbl_80348498, lbl_8034849C);
    } else {
        BreedingRecord* partner = FindCowRecordById(records, partnerId);
        if (partner) {
            kind = partner->kind;
            disposition = partner->disposition;
        }
#ifndef __MWERKS__
        else {
            // Retail stores unset attributes on a failed lookup. Keep this order pending.
            return false;
        }
#endif
    }
    BreedingRecord* animal = FindCowRecordById(records, animalId);
    animal->partnerKind = kind;
    animal->partnerDisposition = disposition;
    StartOrderedCowPregnancy(FindCowRecordById(records, animalId));
    return true;
}

static inline void ClearFlag(PriorityMask& mask, u32 index) {
#ifdef __MWERKS__
    mask[index].value = 0;
#else
    // Standard C++ requires a named bit proxy to assign its value.
    PriorityBit flag = mask[index];
    flag.value = 0;
#endif
}

void FulfillBreedingOrder(void*) {
    AnimalOrderFlags* save = reinterpret_cast<AnimalOrderFlags*>(gSaveGame + 0x10000);
    const BreedingOrder& order = ActiveOrder(save);
    if (save->flags.Get(0x38)) {
        s32 animalId = order.animal;
        s32 partnerId = order.partner;
        if (!Breed(animalId, partnerId)) {
            return;
        }
        ClearFlag(save->flags, 0x38);
    }
}

void FulfillDeferredBreedingOrder(void*) {
    AnimalOrderFlags* save = reinterpret_cast<AnimalOrderFlags*>(gSaveGame + 0x10000);
    const BreedingOrder& order = ActiveOrder(save);
    bool pending = false;
    bool primary = true;
    if (save->flags.Get(0x39)) {
        pending = true;
        primary = true;
    } else if (save->flags.Get(0x43)) {
        pending = true;
        primary = false;
    }
    if (pending) {
        s32 animalId = order.animal;
        s32 partnerId = order.partner;
        if (!Breed(animalId, partnerId)) {
            return;
        }
        if (primary) {
            ClearFlag(save->flags, 0x39);
        } else {
            ClearFlag(save->flags, 0x43);
        }
    }
}
}
#endif
