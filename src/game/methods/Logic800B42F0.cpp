#ifdef AWL_HOST
#include "game/BirdRecord.h"

extern "C" void RestoreCompanionHealthFromAffection(CompanionData* self) {
    s32 amount = self->affection.value * 200 / 170 - 352;
    if (amount > 0) {
        self->health.Set(self->health.value + amount);
    }
}
#else
#include "game/Field.h"

extern "C" void RestoreCompanionHealthFromAffection(void* self) {
    s32 amount = Field<s32>(self, 0x6C) * 200 / 170 - 352;
    s32 delta = amount > 0 ? amount : 0;
    // The signed clamping logic also handles decreases, though this caller only adds.
    s32& current = Field<s32>(self, 0x78);
    if (delta < 0) {
        s32 minimum = Field<s32>(self, 0x80);
        if (minimum - delta <= current) {
            current += delta;
        } else {
            current = minimum;
        }
    } else {
        s32 value = current;
        s32 maximum = Field<s32>(self, 0x7C);
        if (delta <= maximum - value) {
            current = value + delta;
        } else {
            current = maximum;
        }
    }
}
#endif
