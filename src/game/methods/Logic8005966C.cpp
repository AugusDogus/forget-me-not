#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/MapContacts.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/SavedPositions.h"
#include "game/Task.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentBehavior.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
typedef FieldStateEvent ResidentCommand;
#else
struct ResidentCommand {
    s32 source;
    s32 type;
    union Data {
        const ActorRoomChange* placement;
        s32 location;
        s32 schedule;
    } data;
};
#endif

extern "C" {
void SetResidentRoomAndPosition(Resident*, s32, const Vec&, bool);
void SetResidentHeading(Resident*, const Vec&);
void SyncResidentScheduleToClock(Resident*);
#ifdef AWL_HOST
void SwitchResidentSchedule(Resident*, u8);
#else
void SwitchResidentSchedule(Resident*, s32);
Method0<4, 0x20, void>* GetResidentMainAction(Resident*);
#endif
void PlayResidentStateMotion(Resident*, s32, s32);
ResidentSave* GetResidentSave(Resident*);
void StartResidentSleep(Resident*);

s32 HandleResidentCommand(Resident* self, const ResidentCommand* command) {
#ifdef AWL_HOST
    switch (command->kind) {
    case ActorRoomChange::Kind: {
        if (!command->data) return 3;
        const ActorRoomChange& placement = *reinterpret_cast<const ActorRoomChange*>(command->data);
        SetResidentRoomAndPosition(self, placement.room, placement.position, true);
        SetResidentHeading(self, placement.heading);
        ReleaseResidentMapKey(self);
        if (command->field00 != 1) GetResidentMainAction(self)->Update();
        return 0;
    }
    case 0x20:
        PlaceResidentAtLocation(self, static_cast<s32>(command->data));
        if (command->field00 != 1) GetResidentMainAction(self)->Update();
        return 0;
    case 0x23:
        SwitchResidentSchedule(self, static_cast<u8>(command->data));
        return 0;
#else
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
#endif
    case 0x24:
        SyncResidentScheduleToClock(self);
        return 0;
    case 0x25:
        StartResidentSleep(self);
        return 0;
    case 0x32: {
        ActorRoomChange placement = {};
        placement.room = self->room;
#ifdef AWL_HOST
        placement.position = self->position;
        placement.heading = self->direction;
#else
        __memcpy(&placement.position, &Field<Vec>(self, 0x4C), sizeof(Vec));
        __memcpy(&placement.heading, &Field<Vec>(self, 0x58), sizeof(Vec));
#endif
        RestoreResidentPlacement(self, placement);
        PlayResidentStateMotion(self, 0, 0);
        SyncResidentScheduleToClock(self);
        return 0;
    }
    default:
        return 3;
    }
}

#ifndef AWL_HOST
extern void* gSceneController;
#endif
static const ContactTarget sameRoomContact = {};
static const ContactTarget roomChangeContact = {};
s32 SetActorPosition(ItemGroup59*, Vec*);

static inline void AdjustHeight(Resident* self, Vec& position) {
#ifdef AWL_HOST
    if (!self->flags.Get(3) && gSceneController->currentMode == self->room) {
        position.y = gMapWorld->GroundHeight(&position);
    }
#else
    bool fixedHeight = Field<PriorityMask>(self, 0x15C)[3].value != 0;
    if (!fixedHeight) {
        s32 currentRoom = Field<s32>(gSceneController, 0x68);
        if (currentRoom == self->room) {
            position.y = gMapWorld->GroundHeight(&position);
        }
    }
#endif
}

static inline void CheckContactIfNeeded(Resident* self, const Vec& position, s32 room, bool check,
                                        const ContactTarget& initial) {
    if (check) {
#ifdef AWL_HOST
        ActorRoomChange::CheckContact(self->contact, self->id, room, position, initial);
#else
        ActorRoomChange::CheckContact(Field<MapContact>(self, 0xF8), self->id, room, position,
                                      initial);
#endif
    }
}

void SetResidentPosition(Resident* self, const Vec& point, bool check) {
    Vec position = point;
    AdjustHeight(self, position);
#ifdef AWL_HOST
    SetActorPosition(self, &position);
#else
    SetActorPosition(&Field<ItemGroup59>(self, 0x30), &position);
#endif
    s32 room = self->room;
#ifdef AWL_HOST
    gSaveGame->rooms[self->id] = room;
    gSaveGame->positions[self->id] = position;
#else
    gSaveGame->SetPosition(self->id, room, position);
#endif
    CheckContactIfNeeded(self, position, room, check, sameRoomContact);
}

void SetResidentRoomAndPosition(Resident* self, s32 room, const Vec& point, bool check) {
    Vec position = point;
    AdjustHeight(self, position);
#ifdef AWL_HOST
    SetActorLocation(self, room, &position);
#else
    SetActorLocation(&Field<ItemGroup59>(self, 0x30), room, &position);
#endif
#ifdef AWL_HOST
    gSaveGame->rooms[self->id] = room;
    gSaveGame->positions[self->id] = position;
#else
    gSaveGame->SetPosition(self->id, room, position);
#endif
    CheckContactIfNeeded(self, position, room, check, roomChangeContact);
}
}
