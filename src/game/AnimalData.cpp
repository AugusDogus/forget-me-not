#include "game/AnimalData.h"

extern "C" {
void* memset(void*, int, u32);
bool IsBarnActorId(s32);
bool IsCoopActorId(s32);
AnimalRecord* FindBirdRecordById(AnimalData*, s32, s32);
AnimalRecord* FindLivestockRecordById(AnimalData*, s32, s32);
AnimalRecord* FindHorseRecordById(AnimalData*, s32);
AnimalRecord* FindCowRecordById(AnimalData*, s32);

static inline AnimalRecord* AnimalAt(AnimalData* self, AnimalSlot* slots, s32 type, u32 index) {
    AnimalSlot* slot = FindNthAnimalSlotOfType(self, slots, 8, type, index);
    return !slot ? NULL : slot->Record();
}

u32 CountBirds(AnimalData* self) {
    u32 count = 0;
    for (u32 i = 0; i < 8; ++i) {
        switch (self->birds[i].type) {
        case 0:
        case 1:
            ++count;
            break;
        }
    }
    return count;
}

u32 CountLivestock(AnimalData* self) {
    u32 count = 0;
    for (u32 i = 0; i < 8; ++i) {
        switch (self->livestock[i].type) {
        case 2:
        case 3:
        case 4:
        case 5:
            ++count;
            break;
        }
    }
    return count;
}

u32 CountLivestockByKind(AnimalData* self, s32 kind) {
    u32 count = 0;
    s32 type;
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        for (u32 i = 0; i < 8; ++i) {
            AnimalSlot* slot = FindNthAnimalSlotOfType(self, self->livestock, 8, 4, i);
            if (!slot) {
                continue;
            }
            if (slot->Record()) {
                ++count;
            }
        }
        break;
    case 27:
        for (u32 i = 0; i < 8; ++i) {
            AnimalSlot* slot = FindNthAnimalSlotOfType(self, self->livestock, 8, 5, i);
            if (!slot) {
                continue;
            }
            if (slot->Record()) {
                ++count;
            }
        }
        break;
    case 24:
        type = 3;
        goto countType;
    case 25:
    case 26:
        type = 2;
    countType:
        for (u32 i = 0; i < 8; ++i) {
            AnimalSlot* slot = FindNthAnimalSlotOfType(self, self->livestock, 8, type, i);
            if (!slot) {
                continue;
            }
            AnimalRecord* animal = slot->Record();
            if (animal && kind == animal->kind) {
                ++count;
            }
        }
        break;
    }
    return count;
}

u32 CountBirdsBySpecies(AnimalData* self, s32 kind) {
    u32 count = 0;
    s32 type;
    switch (kind) {
    case 0:
    case 1:
    case 2:
        type = 0;
        goto countType;
    case 3:
    case 4:
        type = 1;
    countType:
        for (u32 i = 0; i < 8; ++i) {
            AnimalSlot* slot = FindNthAnimalSlotOfType(self, self->birds, 8, type, i);
            if (!slot) {
                continue;
            }
            if (slot->Record()) {
                ++count;
            }
        }
        break;
    }
    return count;
}

AnimalRecord* FindAnimalRecord(AnimalData* self, s32 id) {
    if (IsBarnActorId(id)) {
        AnimalRecord* first = FindLivestockRecordById(self, 25, id);
        AnimalRecord* second = FindLivestockRecordById(self, 24, id);
        AnimalRecord* third = FindHorseRecordById(self, id);
        AnimalRecord* fourth = FindCowRecordById(self, id);
        if (first) {
            return first;
        }
        if (second) {
            return second;
        }
        if (third) {
            return third;
        }
        if (fourth) {
            return fourth;
        }
        return NULL;
    }
    if (IsCoopActorId(id)) {
        AnimalRecord* first = FindBirdRecordById(self, 0, id);
        AnimalRecord* second = FindBirdRecordById(self, 3, id);
        if (first) {
            return first;
        }
        if (second) {
            return second;
        }
        return NULL;
    }
    return NULL;
}

AnimalRecord* GetBirdRecordByIndex(AnimalData* self, s32 kind, u32 index) {
    switch (kind) {
    case 0:
    case 1:
    case 2:
    default:
        return AnimalAt(self, self->birds, 0, index);
    case 3:
    case 4:
        return AnimalAt(self, self->birds, 1, index);
    }
}

AnimalRecord* GetSheepOrGoatRecordByIndex(AnimalData* self, s32 kind, u32 index) {
    AnimalRecord* result;
    switch (kind) {
    case 24:
    default:
        result = AnimalAt(self, self->livestock, 3, index);
        break;
    case 25:
    case 26:
        return AnimalAt(self, self->livestock, 2, index);
    }
    return result;
}

void InitializeAnimalSlots(AnimalData*, AnimalSlot* slot, u32 count, s32 firstId) {
    for (u32 i = 0; i < count; ++i, ++slot) {
#ifdef AWL_HOST
        slot->ClearStorage();
#else
        memset(slot->storage, 0, sizeof(slot->storage));
#endif
        slot->type = 6;
        slot->id = firstId + i;
    }
}
}
