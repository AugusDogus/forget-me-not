#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"

struct RoomData {
    u8 data[0x29C78];
    Vec positions[65];
    Vec directions[65];
    RoomId rooms[65];
};

extern "C" {
extern RoomData* gSaveGame;
ResidentSave* GetResidentSave(Resident*);
u32 ResidentProfileValue(const ResidentSave*, s32);
Vec NormalizeOrUnitZ(const Vec*);
void StartResidentLookAt(Resident*, s32);
void EndResidentLookAt(Resident*);

void UpdateResidentPlayerLookTarget(void* self) {
    if (ResidentProfileValue(GetResidentSave(Field<Resident*>(self, 8)), 0) >= 70) {
        RoomData* save = gSaveGame;
        Resident* actor = Field<Resident*>(self, 8);
        RoomId currentRoom = static_cast<RoomId>(actor->room);
        if (save->rooms[0] == currentRoom) {
            Vec position = save->positions[0];
            Vec current = Field<Vec>(actor, 0x4C);
            current.y = 0.0f;
            position.y = 0.0f;
            if (PSVECSquareDistance(&position, &current) < 25.0f) {
                Vec delta;
                PSVECSubtract(&position, &current, &delta);
                if (PSVECMag(&delta) >= 0.123f) {
                    Vec direction = NormalizeOrUnitZ(&delta);
                    Vec facing = NormalizeOrUnitZ(&Field<Vec>(Field<Resident*>(self, 8), 0x58));
                    if (PSVECDotProduct(&direction, &facing) >= 0.5f) {
                        StartResidentLookAt(Field<Resident*>(self, 8), 0);
                        return;
                    }
                }
            }
            EndResidentLookAt(Field<Resident*>(self, 8));
        }
    }
}

bool IsPlayerNearResident(void* self) {
    RoomData* save = gSaveGame;
    Resident* actor = Field<Resident*>(self, 8);
    RoomId currentRoom = static_cast<RoomId>(actor->room);
    if (save->rooms[0] == currentRoom) {
        Vec position = save->positions[0];
        Vec current = Field<Vec>(actor, 0x4C);
        current.y = 0.0f;
        position.y = 0.0f;
        return PSVECSquareDistance(&position, &current) <= 4.0f;
    }
    return false;
}
}
