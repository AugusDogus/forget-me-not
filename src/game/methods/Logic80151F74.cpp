#include "game/Affection.h"
#ifdef AWL_HOST
#include "game/WildPlant.h"
#endif

extern "C" {
extern const u8 lbl_8034B620[4];

void SetPartnerAffectionSlot(Affection* self, s32 index) {
    self->type = lbl_8034B620[index];
}
}

extern "C" void AdjustPartnerAffection(Affection* self, s8 delta) {
    u8 current = self->points;
    int value = current + delta;
    if (value < 0) {
        value = 0;
    } else if (value > 100) {
        value = 100;
    }
    self->points = value;
}

extern "C" {
extern const u8 lbl_8034B624[5];

bool MeetsPartnerAffectionThreshold(const Affection* self, s32 level) {
    return self->points >= lbl_8034B624[level];
}
}

#ifdef AWL_HOST
GplInstance* WildPlantManager::Model(s32 index) const {
    return models[index];
}
#else
extern "C" s32 GetWildPlantModel(const u8* self, s32 index) {
    return reinterpret_cast<const s32*>(self + 0x80)[index];
}
#endif
