#include "game/Field.h"
#include "game/AnimalData.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"

typedef Livestock BarnAnimal;
#else
struct BarnAnimal : AnimalRecord {
    u8 field24[0x70 - 0x24];
    s32 field70;
    u8 field74[8];
    s32 field7C;

    s32 Score() const {
        return field70;
    }

    s32 Kind() const {
        return kind;
    }

    s32 ParentValue() const {
        return field7C;
    }
};
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern u32 lbl_80347780;
#ifdef AWL_HOST
s32 IsCalfKind(s32);
s32 IsYoungCattleKind(u32);
bool IsCowInEarlyPregnancy(BarnAnimal*);
s32 IsCowPregnant(BarnAnimal*);
u8 HasCowRecentlyCalved(BarnAnimal*);
bool RollCowBreedingSuccess(const BarnAnimal*, u32, u32);
#else
bool IsCalfKind(s32);
bool IsYoungCattleKind(s32);
bool IsCowInEarlyPregnancy(BarnAnimal*);
bool IsCowPregnant(BarnAnimal*);
bool HasCowRecentlyCalved(BarnAnimal*);
bool RollCowBreedingSuccess(BarnAnimal*, s32, s32);
#endif
void StartNaturalCowPregnancy(BarnAnimal*);
}

extern "C" AnimalSlot* FindNthAnimalSlotOfType(AnimalData*, AnimalSlot* slot, u32 count, s32 type, u32 index) {
    u32 seen = 0;
    for (u32 i = 0; i < count; ++i, ++slot) {
        if (slot->type == type) {
            if (index == seen) {
                return slot;
            }
            ++seen;
        }
    }
    return NULL;
}

static inline AnimalSlot* FindEmpty(AnimalSlot* slot, u32 index) {
    for (u32 i = 0; i < 8; ++i, ++slot) {
        if (slot->type == 6 && index-- == 0) {
            return slot;
        }
    }
    return NULL;
}

template <class T>
static inline T* AnimalAt(AnimalData* self, AnimalSlot* slots, s32 type, u32 index) {
    AnimalSlot* slot = FindNthAnimalSlotOfType(self, slots, 8, type, index);
    if (slot == NULL) {
        return NULL;
    }
    return reinterpret_cast<T*>(slot->storage);
}

extern "C" {
AnimalSlot* FindAnimalSlotByTypeAndId(AnimalData*, AnimalSlot* slot, u32 count, s32 type, s32 id) {
    for (u32 i = 0; i < count; ++i, ++slot) {
        if (slot->id == id && slot->type == type) {
            return slot;
        }
    }
    return NULL;
}

s32 GetLivestockSlotType(AnimalData*, s32 kind) {
    switch (kind) {
    case 23:
    default:
        return 4;
    case 24:
        return 3;
    case 25:
    case 26:
        return 2;
    case 27:
        return 5;
    }
}

s32 GetDuckPairHatchCounter(AnimalData* self) {
    s32 sexes = 0;
    for (u32 i = 0; i < 8; ++i) {
        AnimalRecord* bird = AnimalAt<AnimalRecord>(self, self->birds, 1, i);
        if (!bird) {
            continue;
        }
        switch (bird->sex) {
        case 0:
            sexes |= 1;
            break;
        case 1:
            sexes |= 2;
            break;
        }
    }
    if (sexes == 3) {
#ifdef AWL_HOST
        return gSaveGame->eventFlags.counters[34] - 1;
#else
        return Field<s32>(gSaveGame, 0x1221C) - 1;
#endif
    }
    return 0;
}

static inline u32 RandomRange(const u32& min, u32 max) {
    return min + NextRandom() % (max - min + 1);
}

static inline u32 RemainingSlots(AnimalData* self) {
    u32 count = 0;
    for (s32 i = 0; i < 8; ++i) {
        switch (self->livestock[i].type) {
        case 2:
        case 3:
        case 4:
        case 5:
            ++count;
            break;
        }
    }
    return 8 - count;
}

void TryNaturalCowBreeding(AnimalData* self) {
    if (!RemainingSlots(self)) {
        return;
    }
    BarnAnimal* males[8];
    BarnAnimal* females[8];
    u8 maleCount = 0;
    u8 femaleCount = 0;
    for (u32 i = 0; i < 8; ++i) {
        BarnAnimal* animal = AnimalAt<BarnAnimal>(self, self->livestock, 4, i);
        if (!animal) {
            break;
        }
        if (IsCalfKind(animal->kind) || IsYoungCattleKind(animal->kind)) {
            continue;
        }
        if (animal->sex == 0) {
            if (!animal->Sick()) {
                males[maleCount++] = animal;
            }
        } else {
            if (IsCowInEarlyPregnancy(animal)) {
                return;
            }
            if (!animal->Sick() && !IsCowPregnant(animal) && !HasCowRecentlyCalved(animal)) {
                females[femaleCount++] = animal;
            }
        }
    }
    if (maleCount == 0 || femaleCount == 0) {
        return;
    }
    if (femaleCount >= 2) {
        for (s32 i = 0; i < femaleCount; i++) {
            for (s32 j = 0; j < femaleCount; j++) {
#ifdef AWL_HOST
                if (females[i]->affection.value > females[j]->affection.value) {
#else
                if (females[i]->Score() > females[j]->Score()) {
#endif
                    BarnAnimal* temp = females[i];
                    females[i] = females[j];
                    females[j] = temp;
                }
            }
        }
    }
    for (s32 i = 0; i < femaleCount; i++) {
        u32 index = RandomRange(lbl_80347780, maleCount - 1);
#ifdef AWL_HOST
        if (RollCowBreedingSuccess(females[i], males[index]->Kind(), males[index]->health.value)) {
#else
        if (RollCowBreedingSuccess(females[i], males[index]->Kind(), males[index]->ParentValue())) {
#endif
            StartNaturalCowPregnancy(females[i]);
            return;
        }
    }
}

s32 GetHorseId(AnimalData* self) {
    AnimalRecord* animal = AnimalAt<AnimalRecord>(self, self->livestock, 5, 0);
    if (!animal) {
        return -1;
    }
    return animal->id;
}

s32 FindCalfId(AnimalData* self) {
    for (u32 i = 0; i < 8; ++i) {
        AnimalRecord* animal = AnimalAt<AnimalRecord>(self, self->livestock, 4, i);
        if (animal && IsCalfKind(animal->kind)) {
            return animal->id;
        }
    }
    return -1;
}

bool HasSickAnimalInRange(AnimalData* self, s32 first, s32 last) {
    for (s32 id = first; id <= last; ++id) {
        AnimalRecord* record = FindAnimalRecord(self, id);
        if (record && record->Sick()) {
            return true;
        }
    }
    return false;
}

s32 GetEmptyLivestockSlotId(AnimalData* self, u32 index) {
    return FindEmpty(self->livestock, index)->id;
}

s32 GetEmptyBirdSlotId(AnimalData* self, u32 index) {
    return FindEmpty(self->birds, index)->id;
}
}
