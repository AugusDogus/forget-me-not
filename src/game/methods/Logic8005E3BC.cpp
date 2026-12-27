#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
extern "C" {
const s32* GetResidentActivity(const Resident*);
void ChangeResidentActivity(Resident*, s32);

void StartResidentSleep(Resident* self) {
    ChangeResidentActivity(self, 1);
}
#else
extern "C" {
extern void* gSaveGame;
s32* ReplaceResidentTask(s32, void*, Resident*);
s8 SetSavedResidentTaskType(ResidentSave*, s32);

void StartResidentSleep(Resident* self) {
    ResidentSave* save = SavedResident(gSaveGame, self->id);
    s32* action = ReplaceResidentTask(1, &Field<u8>(self, 0x178), self);
    SetSavedResidentTaskType(save, *action);
}

#endif
s32 GetFamilyWakeEvent(const Resident* self, u32 events) {
#ifdef AWL_HOST
    if (!(events & 0x600) && *GetResidentActivity(self) == 1) {
        s32 room = self->room;
        if (room == gSaveGame->rooms[0]) {
#else
    if (!(events & 0x600) && Field<s32>(self, 0x178) == 1) {
        void* data = gSaveGame;
        s32 room = self->room;
        if (room == Field<s32>(data, 0x2A290)) {
#endif
            u32 chapter = gClock->Chapter();
            switch (self->id) {
            case 1:
                if (chapter >= 2 && room == 5) {
                    return 0x158;
                }
                break;
            case 2:
            case 3:
            case 4:
#ifdef AWL_HOST
                if (self->id == gSaveGame->spouse) {
#else
                if (self->id == Field<s32>(data, 0x27E54)) {
#endif
                    if (chapter >= 3) {
                        if (room == 6) {
                            return 0x154;
                        }
                    } else if (room == 3) {
                        return 0x153;
                    }
                }
                break;
            }
        }
    }
    return -1;
}

s32 GetFamilyBedtimeEvent(const Resident* self, u32 events) {
#ifdef AWL_HOST
    if (!(events & 0x600) && *GetResidentActivity(self) != 1) {
        s32 room = self->room;
        if (room == gSaveGame->rooms[0]) {
#else
    if (!(events & 0x600) && Field<s32>(self, 0x178) != 1) {
        void* data = gSaveGame;
        s32 room = self->room;
        if (room == Field<s32>(data, 0x2A290)) {
#endif
            u32 chapter = gClock->Chapter();
            switch (self->id) {
            case 1:
                if (chapter < 2) {
                    if (room == 3) {
                        return 0x37;
                    }
                    if (room == 4) {
                        return 0x38;
                    }
                } else if (room == 5) {
                    return 0x157;
                }
                break;
            case 2:
            case 3:
            case 4:
#ifdef AWL_HOST
                if (self->id == gSaveGame->spouse) {
#else
                if (self->id == Field<s32>(data, 0x27E54)) {
#endif
                    if (chapter < 3) {
                        if (room == 3) {
                            return 0x155;
                        }
                    } else if (room == 6) {
                        return 0x156;
                    }
                }
                break;
            }
        }
    }
    return -1;
}
}
