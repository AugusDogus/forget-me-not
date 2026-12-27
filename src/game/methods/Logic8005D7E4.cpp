#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

struct LocationInfo {
    explicit LocationInfo(s32 location);

    virtual ~LocationInfo() {}

    bool HasFlag(const u32&) const;
    const void* record;
};

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
#endif
extern u32 lbl_80346C64;
extern u32 lbl_80346C68;
extern u32 lbl_80346C6C;
extern u32 lbl_80346C70;
extern u32 lbl_80346C74;
u32 ResidentProfileValue(const ResidentSave*, s32);

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline s32 EarlyAction(Resident* self) {
    ResidentSave* save = SavedResident(gSaveGame, self->id);
    RoomActors* actors = roomActors;
    s32 condition = actors->FirstCondition();
    bool unavailable =
        (condition == 5 || condition == 2 || condition == 4 || condition == 3) || condition == 1;
    bool blocked = actors->Blocked(1);
    bool alternate = !LocationInfo(save->location).HasFlag(lbl_80346C64) &&
                     ResidentProfileValue(save, 0) >= Roll(lbl_80346C68, lbl_80346C6C) && !unavailable &&
                     !blocked && static_cast<s32>(Roll(lbl_80346C70, lbl_80346C74)) <= 50;
#ifdef AWL_HOST
    bool available = !gRuntimeState->field3F1 && !unavailable && !blocked;
#else
    bool available = !Field<u8>(gRuntimeState, 0x3F1) && !unavailable && !blocked;
#endif
    if (alternate) {
        s32 result = 8;
        if (available) {
            result = 4;
        }
        return result;
    }
    s32 result = 7;
    if (available) {
        result = 3;
    }
    return result;
}

s32 ChooseResidentTargetIndex(Resident* self, bool special) {
    if (self->id == 1) {
        if (gClock->Chapter() <= 1) {
            if (special) {
                return 5;
            }
            return EarlyAction(self);
        }
        s32 result = 9;
        if (special) {
            result = 10;
        }
        return result;
    }
    s32 result = 11;
    if (special) {
        result = 12;
    }
    return result;
}
}
