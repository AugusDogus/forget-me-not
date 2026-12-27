#include "game/SavedPositions.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/MapContacts.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
extern "C" void SetResidentRoomAndPosition(Resident*, s32, const Vec&, bool);
extern "C" void SetResidentHeading(Resident*, const Vec&);

extern "C" void RestoreResidentPlacement(Resident* self, ActorRoomChange placement) {
    self->flags[3].value = 0;
    SetResidentRoomAndPosition(self, placement.room, placement.position, true);
    SetResidentHeading(self, placement.heading);
    self->flags[4].value = 0;
    self->object.enabled = true;
}
#else
extern "C" {
extern void* gSceneController;
extern const ContactTarget lbl_8024EF20;

static inline void AdjustHeight(Resident* self, Vec& position) {
    bool fixedHeight = Field<PriorityMask>(self, 0x15C)[3].value != 0;
    if (!fixedHeight) {
        s32 currentRoom = Field<s32>(gSceneController, 0x68);
        if (currentRoom == self->room) {
            position.y = gMapWorld->GroundHeight(&position);
        }
    }
}

static inline void SetPosition(Resident* self, s32 room, const Vec& point, bool check) {
    Vec position = point;
    AdjustHeight(self, position);
    SetActorLocation(&Field<ItemGroup59>(self, 0x30), room, &position);
    gSaveGame->SetPosition(self->id, room, position);
    if (check) {
        ActorRoomChange::CheckContact(Field<MapContact>(self, 0xF8), self->id, room, position,
                                      lbl_8024EF20);
    }
}
}

static inline void SetHeading(Resident* self, const Vec& heading) {
    CopyVector(&Field<Vec>(self, 0x58), &heading);
    gSaveGame->SetHeading(self->id, heading);
}

struct ResidentPlacementState {
    GameTime time;
    PriorityMask flags;

    void UseGroundHeight() {
        flags[3].value = 0;
    }
};

extern "C" void RestoreResidentPlacement(Resident* self, ActorRoomChange placement) {
    ResidentPlacementState& status = Field<ResidentPlacementState>(self, 0x154);
    status.UseGroundHeight();
    SetPosition(self, placement.room, placement.position, true);
    SetHeading(self, placement.heading);
    status.flags[4].value = 0;
    Field<MapObjectBase>(self, 0xC0).enabled = true;
}
#endif
