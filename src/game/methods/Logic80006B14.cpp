#include "game/Field.h"

extern "C" u32 GetRemainingMapMilkCapacity(const void* self) {
    u32 count = Field<u32>(self, 4);
    return count < 80 ? 80 - count : 0;
}
