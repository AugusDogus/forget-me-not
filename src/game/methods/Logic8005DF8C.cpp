#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#include "game/SavedPositions.h"
#include "game/Singleton.h"

static inline bool UsesRoomGroup(s32 room) {
    switch (room) {
    case 18:
    case 19:
    case 33:
    case 34:
    case 35:
    case 36:
    case 43:
    case 44:
        return true;
    default:
        return false;
    }
}

extern "C" bool IsResidentInRoom(const RoomActors*, s32, RoomId);

static inline bool Occupied(const RoomId& room, s32 exclude) {
    RoomActors* actors = Singleton<RoomActors, &roomActors>::Instance();
    RoomGroup group(room);
    u32 count = group.Count();
    for (u32 i = 0; i < count; ++i) {
        s32 id = group.Member(i);
        if (id != exclude && !actors->Blocked(id) && IsResidentInRoom(actors, id, room)) {
            return true;
        }
    }
    return false;
}

extern "C" {
bool IsHouseholdActor(s32);

static inline RoomId CurrentRoom(Resident* self) {
    return static_cast<RoomId>(self->room);
}

bool IsEligibleResidentRoomPartner(Resident* self, bool skipRoom, s32 other) {
    RoomId room;
    s32 otherRoom;
    RoomActors* actors;
    bool player = other == 0;
    if (player && IsHouseholdActor(self->id)) {
        return false;
    }
    room = CurrentRoom(self);
    otherRoom = gSaveGame->rooms[other];
    actors = roomActors;
    RoomGroup group(room);
    if (other == 1 && (actors->FirstMode7() || actors->FirstMode8())) {
        return false;
    }
    if (group.HasMember(other)) {
        return false;
    }
    if (skipRoom) {
        switch (room) {
        case 34:
        case 36:
        case 44:
            if (!Occupied(room, self->id)) {
                return player ? group.Contains(otherRoom) : actors->InGroup(other, group.id);
            }
            return player ? room == otherRoom : IsResidentInRoom(actors, other, room);
        case 33:
        case 35:
        case 43:
            return RoomGroup(room).Contains(otherRoom);
        default:
            if (self->id == 27 || self->id == 10) {
                return player ? group.Contains(otherRoom) : actors->InGroup(other, group.id);
            }
            return player ? room == otherRoom : IsResidentInRoom(actors, other, room);
        }
    }
    if (self->id == 7 && other == 0) {
        return false;
    }
    if (UsesRoomGroup(room)) {
        return player ? group.Contains(otherRoom) : actors->InGroup(other, group.id);
    }
    return player ? room == otherRoom : IsResidentInRoom(actors, other, room);
}
}
