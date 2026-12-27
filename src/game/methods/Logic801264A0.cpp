#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
extern u8* gSaveGame;
void* FindAnimalRecord(void* animals, s32 id);
#endif
extern void* gAnimalActors;
s32 GetAnimalIdForActor(void* table, s32 id);
}

extern "C" s32 FindChildDialogueActorIndex(s32 actor) {
    s32 actors[] = {7,  8, 9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
                    23, 5, 24, 25, 4,  26, 27, 3,  6,  28, 29, 30, 2,  31, 35, 36};
    s32 index;
    for (index = 0; index < 32; ++index) {
        if (actor == actors[index]) {
            return index;
        }
    }
    return index;
}

static inline u8 IsPending(u32 bit) {
#ifdef AWL_HOST
    return gSaveGame->eventFlags.pending.Test(bit);
#else
    return Field<PackedArray>(gSaveGame, 0x123B4).Get(bit) ? 1 : 0;
#endif
}

extern "C" u8 CanStartResidentLocationInteraction(s32 actor) {
    if (actor == 36) {
#ifdef AWL_HOST
        SaveGame* save = gSaveGame;
        const ResidentRecord* resident = SavedResident(save, actor);
        if (!resident->introduced || (IsPending(0) && resident->field12 < 10)) return 0;
        if (gRuntimeState->field3F3 && roomActors->AtLocation(actor, 129)) {
            if (!save->player.item) {
                s32 carried = save->player.carried;
#else
        if (!Field<u8>(SavedResident(gSaveGame, actor), 0xC)) {
            return 0;
        }
        if (IsPending(0) && Field<u8>(SavedResident(gSaveGame, actor), 0x12) < 10) {
            return 0;
        }
        if (Field<u8>(gRuntimeState, 0x3F3) && roomActors->AtLocation(actor, 129)) {
            u8* save = gSaveGame;
            if (!Field<s32>(save, 0x11CC4)) {
                s32 carried = Field<s32>(save, 0x11CC8);
#endif
                switch (carried) {
                case 0:
                    return 1;
                case 2:
                    return 0;
                case 56:
                case 57:
                case 58:
                case 59:
                case 60:
                    return 1;
                case 48:
                case 49:
                case 50:
                case 51:
                case 52:
                case 53:
                case 54:
                case 55: {
#ifdef AWL_HOST
                    AnimalRecord* record = FindAnimalRecord(&save->animals, GetAnimalIdForActor(gAnimalActors, carried));
                    if (!record) return 0;
                    switch (record->variant) {
#else
                    void* record = FindAnimalRecord(save + 0x27E60, GetAnimalIdForActor(gAnimalActors, carried));
                    switch (Field<s32>(record, 4)) {
#endif
                    case 3:
                    case 4:
                        return 0;
                    case 0:
                    case 1:
                    case 2:
                        return 1;
                    default:
                        return 0;
                    }
                }
                default:
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    }
    return 0;
}

#ifdef AWL_HOST
extern "C" void ClearPendingTopic(EventFlags* self, u32 index) {
    self->pending.Set(index, false);
}
#else
static inline void ClearPending(const PriorityBit& bit) {
    const_cast<PriorityBit&>(bit).value = 0;
}

extern "C" void ClearPendingTopic(void* self, u32 index) {
    ClearPending(Field<PriorityMask>(self, 0x33C)[index]);
}
#endif
