#include "game/Field.h"
#ifdef AWL_HOST
#include "game/CropSave.h"
#endif

extern "C" {

void fn_80095EAC() {}

void fn_80095EB0() {}

void fn_800964EC() {}

void fn_80096994() {}

s32 fn_80096EF0() { return 3; }

#ifdef AWL_HOST
void RefillCropWater(CropSave* self) { self->water = 9000; }

u8 GetTilledPlotDays(const CropSave* self) { return self->field21; }
#else
void RefillCropWater(void* self) { Field<u16>(self, 0xA) = 0x2328; }

u8 GetTilledPlotDays(const void* self) { return Field<u8>(self, 0x21); }

#endif
} // extern "C"
