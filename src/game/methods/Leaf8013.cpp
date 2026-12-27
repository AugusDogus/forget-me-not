#include "game/Field.h"
#ifdef AWL_HOST
#include "game/OrderManager.h"
#endif

extern "C" {

extern u32 lbl_803493D8;
extern f32 lbl_803493DC;
extern u32 environmentAmbientColor;
extern u32 environmentSunlightColor;

u32 GetEnvironmentShadeColor() { return lbl_803493D8; }

void SetEnvironmentBrightness(f32 value) { lbl_803493DC = value; }

f32 GetEnvironmentBrightness() { return lbl_803493DC; }

u32 GetEnvironmentAmbientColor() { return environmentAmbientColor; }

u32 GetEnvironmentSunlightColor() { return environmentSunlightColor; }

#ifdef AWL_HOST
s32 GetLivestockOrderIndex(s32 kind) { return kind; }
s32 GetPoultryOrderIndex(s32 variant) { return 25 + variant; }
s32 GetLivestockKindFromOrderIndex(s32 index) { return index; }
#else
void GetLivestockOrderIndex() {}

u8* GetPoultryOrderIndex(u8* self) { return self + 0x19; }

void GetLivestockKindFromOrderIndex() {}
#endif

#ifdef AWL_HOST
s32 GetDeliveredAnimalId(const OrderManager* self) { return self->current; }
#else
u32 GetDeliveredAnimalId(const void* self) { return Field<u32>(self, 0x370); }
#endif

} // extern "C"
