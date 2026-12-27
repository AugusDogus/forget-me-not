#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" bool IsActorAtFarm(s32 actor) {
    const s32 room = gSaveGame->rooms[actor];
    if (roomActors->InRoom(actor, 1)) {
        return gMapWorld->InFarm(room, &gSaveGame->positions[actor]);
    }
    for (s32 group = 1; group <= 8; ++group) {
        if (RoomGroup(group).Contains(room)) return true;
    }
    return false;
}
#else
struct SavedActorLocations {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    s32 Room(s32 id) const {
        return rooms[id];
    }

    Vec* Position(s32 id) {
        return &positions[id];
    }
};

extern "C" SavedActorLocations* gSaveGame;

extern "C" u8 IsActorAtFarm(s32 actor) {
    if (roomActors->InRoom(actor, 1)) {
        if (gMapWorld->InFarm(gSaveGame->Room(actor), gSaveGame->Position(actor))) {
            return 1;
        }
    } else {
        if (RoomGroup(1).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(2).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(3).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(4).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(5).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(6).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(7).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
        if (RoomGroup(8).Contains(gSaveGame->Room(actor))) {
            return 1;
        }
    }
    return 0;
}
#endif
