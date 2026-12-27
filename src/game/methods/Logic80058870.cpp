#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

extern "C" {
extern void* gSaveGame;
extern void* gEventManager;
ResidentSave* GetResidentSave(Resident*);
const s32* GetResidentTask(Resident*);
const s32* GetResidentMainAction(Resident*);
void StartResidentSleep(Resident*);
s32 GetFamilyBedtimeEvent(Resident*, u32);
bool TryStartEventIfAllowed(void*, s32, s32, s32);

bool TryStartResidentSleep(Resident* self, u32 flags) {
    s32 state = *GetResidentTask(self);
    if (state != 1 && state != 0) {
        GameClock* clock = gClock;
        if (Field<GameTime>(GetResidentSave(self), 0x3C) < *clock) {
            if (flags & 0x600) {
                StartResidentSleep(self);
                return true;
            }
            if (!(flags & 0x800)) {
                s32 spouse = Field<s32>(gSaveGame, 0x27E54);
                if (self->id == 1 || self->id == spouse) {
                    switch (*GetResidentMainAction(self)) {
                    case 4:
                    case 5:
                        return false;
                    }
                    s32 action = GetFamilyBedtimeEvent(self, flags);
                    if (action != -1) {
                        return TryStartEventIfAllowed(gEventManager, action, 0, 0);
                    }
                }
            }
        }
    }
    return false;
}
}
