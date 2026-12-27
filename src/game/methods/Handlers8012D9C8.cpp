#include "game/Field.h"

#ifndef AWL_HOST
extern "C" {
u8 HasWaypointData(void*);

s32 IsPathCursorAtLastWaypoint(void* self) {
    s32 value;

    value = 0;
    if ((HasWaypointData(Field<void*>(self, 4)) != 0) &&
        (Field<u32>(self, 8) >= (u32)(Field<s32>(Field<void*>(self, 4), 8) - 1))) {
        value = 1;
    }
    return value;
}
}
#endif
