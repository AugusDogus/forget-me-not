#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/MapContacts.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/SavedPositions.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct ResidentCommand {
    s32 source;
    s32 type;
    union Data {
        const ActorRoomChange* placement;
        s32 location;
        s32 schedule;
    } data;
};

extern "C" {
void SetResidentRoomAndPosition(Resident*, s32, const Vec&, bool);
void SetResidentHeading(Resident*, const Vec&);
void SyncResidentScheduleToClock(Resident*);
void SwitchResidentSchedule(Resident*, s32);
void PlayResidentStateMotion(Resident*, s32, s32);
ResidentSave* GetResidentSave(Resident*);
Method0<4, 0x20, void>* GetResidentMainAction(Resident*);
void StartResidentSleep(Resident*);

s32 HandleResidentCommand(Resident* self, const ResidentCommand* command) {
    switch (command->type) {
    case ActorRoomChange::Kind: {
        GetResidentSave(self);
        ActorRoomChange placement = *command->data.placement;
        SetResidentRoomAndPosition(self, placement.room, placement.position, true);
        SetResidentHeading(self, placement.heading);
        ReleaseResidentMapKey(self);
        if (command->source != 1) {
            GetResidentMainAction(self)->Invoke();
        }
        return 0;
    }
    case 0x20:
        PlaceResidentAtLocation(self, command->data.location);
        if (command->source != 1) {
            GetResidentMainAction(self)->Invoke();
        }
        return 0;
    case 0x23:
        SwitchResidentSchedule(self, command->data.schedule);
        return 0;
    case 0x24:
        SyncResidentScheduleToClock(self);
        return 0;
    case 0x25:
        StartResidentSleep(self);
        return 0;
    case 0x32: {
        ActorRoomChange placement = {};
        placement.room = self->room;
        __memcpy(&placement.position, &Field<Vec>(self, 0x4C), sizeof(Vec));
        __memcpy(&placement.heading, &Field<Vec>(self, 0x58), sizeof(Vec));
        RestoreResidentPlacement(self, placement);
        PlayResidentStateMotion(self, 0, 0);
        SyncResidentScheduleToClock(self);
        return 0;
    }
    default:
        return 3;
    }
}

extern void* gSceneController;
static const ContactTarget sameRoomContact = {};
static const ContactTarget roomChangeContact = {};
s32 SetActorPosition(ItemGroup59*, Vec*);

static inline void AdjustHeight(Resident* self, Vec& position) {
    bool fixedHeight = Field<PriorityMask>(self, 0x15C)[3].value != 0;
    if (!fixedHeight) {
        s32 currentRoom = Field<s32>(gSceneController, 0x68);
        if (currentRoom == self->room) {
            position.y = gMapWorld->GroundHeight(&position);
        }
    }
}

static inline void CheckContactIfNeeded(Resident* self, const Vec& position, s32 room, bool check,
                                        const ContactTarget& initial) {
    if (check) {
        ActorRoomChange::CheckContact(Field<MapContact>(self, 0xF8), self->id, room, position,
                                      initial);
    }
}

void SetResidentPosition(Resident* self, const Vec& point, bool check) {
    Vec position = point;
    AdjustHeight(self, position);
    SetActorPosition(&Field<ItemGroup59>(self, 0x30), &position);
    s32 room = self->room;
    gSaveGame->SetPosition(self->id, room, position);
    CheckContactIfNeeded(self, position, room, check, sameRoomContact);
}

void SetResidentRoomAndPosition(Resident* self, s32 room, const Vec& point, bool check) {
    Vec position = point;
    AdjustHeight(self, position);
    SetActorLocation(&Field<ItemGroup59>(self, 0x30), room, &position);
    gSaveGame->SetPosition(self->id, room, position);
    CheckContactIfNeeded(self, position, room, check, roomChangeContact);
}
}
