#include "game/RoomGroup.h"

RoomRecord roomRecords[46] = {
    {2, 0}, {2, 0}, {2, 0}, {1, 1}, {1, 1},
    {1, 1}, {1, 1}, {1, 2}, {1, 3}, {1, 4},
    {1, 5}, {1, 6}, {1, 7}, {1, 8}, {1, 9},
    {1, 10}, {1, 11}, {1, 12}, {1, 13}, {1, 13},
    {1, 14}, {1, 14}, {1, 14}, {1, 14}, {1, 14},
    {1, 14}, {1, 15}, {1, 16}, {1, 16}, {1, 16},
    {1, 16}, {1, 16}, {1, 16}, {1, 17}, {1, 17},
    {1, 18}, {1, 18}, {1, 19}, {1, 20}, {1, 21},
    {1, 22}, {1, 23}, {1, 24}, {1, 25}, {1, 25},
};

RoomInfo::RoomInfo(s32 room) : data(NULL) {
    Set(room);
}

void RoomInfo::Set(s32 room) {
#ifndef __MWERKS__
    // The retail check reads the zero padding at 0x8029869E for room -1.
    // Use the zero entry at the other end of the array on the host.
    if (room == RoomNone) {
        room = 45;
    }
#endif
    data = &roomRecords[room];
}

u8 RoomInfo::IsInterior() const {
    return data->flags & 1;
}

s32 RoomInfo::Group() const {
    return data->group;
}
