#include "game/Field.h"
#include "game/Random.h"

extern "C" {
extern const u32 lbl_8034B7A8;
extern const u32 lbl_8034B7AC;

void StartPetFeedingCooldown(void* self) {
    Field<u32>(self, 0x1F4) = 0;
    u32 minimum = lbl_8034B7A8;
    Field<u32>(self, 0x1F8) = minimum + NextRandom() % (lbl_8034B7AC - minimum + 1);
    Field<bool>(self, 0x1FD) = true;
}
}
