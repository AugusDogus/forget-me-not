#include "game/Field.h"

#ifdef AWL_HOST
#include "game/MapItemData.h"

extern "C" u32 GetRemainingMapMilkCapacity(const MapItemDataManager* self) {
    u32 count = self->count;
#else
extern "C" u32 GetRemainingMapMilkCapacity(const void* self) {
    u32 count = Field<u32>(self, 4);
#endif
    return count < 80 ? 80 - count : 0;
}
