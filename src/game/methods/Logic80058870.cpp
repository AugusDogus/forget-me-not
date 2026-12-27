#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
const s32* GetResidentActivity(Resident*);
const s32* GetResidentMainActionType(Resident*);
#else
extern void* gSaveGame;
#endif
extern void* gEventManager;
ResidentSave* GetResidentSave(Resident*);
const s32* GetResidentTask(Resident*);
const s32* GetResidentMainAction(Resident*);
void StartResidentSleep(Resident*);
s32 GetFamilyBedtimeEvent(Resident*, u32);
bool TryStartEventIfAllowed(void*, s32, s32, s32);

bool TryStartResidentSleep(Resident* self, u32 flags) {
#ifdef AWL_HOST
    s32 state = *GetResidentActivity(self);
#else
    s32 state = *GetResidentTask(self);
#endif
    if (state != 1 && state != 0) {
        GameClock* clock = gClock;
#ifdef AWL_HOST
        if (GetResidentSave(self)->sleepTransition < *clock) {
#else
        if (Field<GameTime>(GetResidentSave(self), 0x3C) < *clock) {
#endif
            if (flags & 0x600) {
                StartResidentSleep(self);
                return true;
            }
            if (!(flags & 0x800)) {
#ifdef AWL_HOST
                s32 spouse = gSaveGame->spouse;
#else
                s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
                if (self->id == 1 || self->id == spouse) {
#ifdef AWL_HOST
                    switch (*GetResidentMainActionType(self)) {
#else
                    switch (*GetResidentMainAction(self)) {
#endif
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
