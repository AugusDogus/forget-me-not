#ifndef GAME_LOCATION_H
#define GAME_LOCATION_H

#include "dolphin/mtx.h"

bool InMap2(void* context, s32 room, const Vec* position);
bool LocationAvailable(s32 id);
u32 MapForLocation(s32 id);
s32 MapForRoom(s32 room, const Vec* position);
extern "C" s32 RoomForMap(u32 map);

#endif
