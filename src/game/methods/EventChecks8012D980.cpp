#include "game/Field.h"

#ifndef AWL_HOST
extern "C" {
u8 HasWaypointData(u32);
extern u32 unitZVector[];

u32* GetPathCursorHeading(u8* self) {
    if (HasWaypointData(Field<u32>(self, 4)) != 0) {
        return (u32*)(self + 0xC);
    }
    return unitZVector;
}
}
#endif
