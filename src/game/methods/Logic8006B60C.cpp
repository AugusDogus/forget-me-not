#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/ResidentAction.h"
#include "game/SaveGame.h"
#else
struct RoomData {
    u8 data[0x29C78];
    Vec positions[65];
    Vec directions[65];
    RoomId rooms[65];
};
#endif

extern "C" {
#ifndef AWL_HOST
extern RoomData* gSaveGame;
#endif
ResidentSave* GetResidentSave(Resident*);
u32 ResidentProfileValue(const ResidentSave*, s32);
Vec NormalizeOrUnitZ(const Vec*);
void StartResidentLookAt(Resident*, s32);
void EndResidentLookAt(Resident*);

#ifdef AWL_HOST
void UpdateResidentPlayerLookTarget(ResidentAction* self) {
    Resident* actor = self->resident;
    if (ResidentProfileValue(GetResidentSave(actor), 0) < 70 || gSaveGame->rooms[0] != actor->room) {
        return;
    }
    Vec delta;
    PSVECSubtract(&gSaveGame->positions[0], &actor->position, &delta);
    delta.y = 0.0f;
    if (PSVECSquareMag(&delta) < 25.0f && PSVECMag(&delta) >= 0.123f) {
        const Vec direction = NormalizeOrUnitZ(&delta);
        const Vec facing = NormalizeOrUnitZ(&actor->direction);
        if (PSVECDotProduct(&direction, &facing) >= 0.5f) {
            StartResidentLookAt(actor, 0);
            return;
        }
    }
    EndResidentLookAt(actor);
}

bool IsPlayerNearResident(ResidentAction* self) {
    Resident* actor = self->resident;
    if (gSaveGame->rooms[0] != actor->room) return false;
    Vec current = actor->position;
    Vec player = gSaveGame->positions[0];
    current.y = player.y = 0.0f;
    return PSVECSquareDistance(&player, &current) <= 4.0f;
}
#else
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
#endif
}
