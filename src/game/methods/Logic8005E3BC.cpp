#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

extern "C" {
extern void* gSaveGame;
s32* ReplaceResidentTask(s32, void*, Resident*);
s8 SetSavedResidentTaskType(ResidentSave*, s32);

void StartResidentSleep(Resident* self) {
    ResidentSave* save = SavedResident(gSaveGame, self->id);
    s32* action = ReplaceResidentTask(1, &Field<u8>(self, 0x178), self);
    SetSavedResidentTaskType(save, *action);
}

s32 GetFamilyWakeEvent(const Resident* self, u32 events) {
    if (!(events & 0x600) && Field<s32>(self, 0x178) == 1) {
        void* data = gSaveGame;
        s32 room = self->room;
        if (room == Field<s32>(data, 0x2A290)) {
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
                if (self->id == Field<s32>(data, 0x27E54)) {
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
    if (!(events & 0x600) && Field<s32>(self, 0x178) != 1) {
        void* data = gSaveGame;
        s32 room = self->room;
        if (room == Field<s32>(data, 0x2A290)) {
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
                if (self->id == Field<s32>(data, 0x27E54)) {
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
