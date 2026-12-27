#include "game/RoomActors.h"
#include "game/RoomGroup.h"

static inline bool Occupied(const RoomId& room, s32 exclude) {
    RoomActors* actors = roomActors;
    RoomGroup group(room);
    u32 count = group.Count();
    for (u32 i = 0; i < count; ++i) {
        s32 id = group.Member(i);
        if (id != exclude && !actors->Blocked(id) && actors->InRoom(id, room)) {
            return true;
        }
    }
    return false;
}

static inline bool Occupied(const RoomGroup& group, s32 exclude) {
    RoomActors* actors = roomActors;
    u32 count = group.Count();
    for (u32 i = 0; i < count; ++i) {
        s32 id = group.Member(i);
        if (id != exclude && !actors->Blocked(id) && actors->InGroup(id, group.id)) {
            return true;
        }
    }
    return false;
}

extern "C" {
bool IsLastResidentLeavingHomeRoom(const RoomId& room, s32 current, s32 actor, s32 destination) {
    if (room == current && !Occupied(room, actor)) {
        return room != destination;
    }
    return false;
}

bool IsLastResidentLeavingHomeGroup(const RoomGroup& group, s32 current, s32 actor, s32 destination) {
    if (group.Contains(current) && !Occupied(group, actor)) {
        return !group.Contains(destination);
    }
    return false;
}
}
