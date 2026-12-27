#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/Affection.h"
#else
struct PercentGauge {
    u8 prefix[0x1C];
    u8 base;
    u8 value;
    u8 previous;
};
#endif

static inline u8 ClampPercent(int value) {
    if (value < 0) {
        value = 0;
    } else if (value > 100) {
        value = 100;
    }
    return value;
}

#ifdef AWL_HOST
extern "C" void RecalculatePartnerAffection(Affection* self, s16 delta) {
    s32 difference = self->points - self->field1E;
    self->field1E = ClampPercent(self->type + delta);
    self->points = ClampPercent(difference + self->field1E);
}
#else
extern "C" void RecalculatePartnerAffection(PercentGauge* self, s16 delta) {
    s32 difference = self->value - self->previous;
    s32 value = self->base + delta;
    self->previous = ClampPercent(value);
    self->value = ClampPercent(difference + self->previous);
}
#endif
