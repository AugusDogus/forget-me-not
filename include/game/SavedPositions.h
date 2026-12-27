#ifndef GAME_SAVED_POSITIONS_H
#define GAME_SAVED_POSITIONS_H

#include "game/Directions.h"
#include "game/MapContacts.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame SavedPositions;
#else
// Indexed by actor slot, including the player, residents and animals.
struct SavedPositions {
    static const s32 SlotCount = 65;

    u8 field00[0x29C78];
    Vec positions[SlotCount];
    Vec headings[SlotCount];
    s32 rooms[SlotCount];

    void SetPosition(s32 id, s32 room, const Vec& position) {
        rooms[id] = room;
        positions[id] = position;
    }

    void SetHeading(s32 id, const Vec& heading) {
        headings[id] = heading;
    }
};

#endif

extern "C" void* __memcpy(void*, const void*, u32);

// The room-change event carries this record by pointer. The player reads updateCamera.
struct ActorRoomChange {
    static const s32 Kind = 0x1F;

    s32 room;
    Vec position;
    Vec heading;
    u8 updateCamera;

    static void CheckContact(MapContact& contact, const s32& id, s32 room, const Vec& position,
                             ContactTarget target) {
        __memcpy(&target.position, &position, sizeof(Vec));
        __memcpy(&target.otherPosition, &origin, sizeof(Vec));
        contact.Check(room, &position, id, &target);
    }
};

struct ItemGroup59;
struct Resident;

extern "C" {
#ifndef AWL_HOST
extern SavedPositions* gSaveGame;
#endif
s32 SetActorLocation(ItemGroup59*, s32 room, Vec* point);
void PlaceResidentAtLocation(Resident*, s32 location);
void RestoreResidentPlacement(Resident*, ActorRoomChange);
void ReleaseResidentMapKey(Resident*);
}

#endif
