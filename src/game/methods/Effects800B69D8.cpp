#include "game/Field.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#endif

extern "C" {
extern s32 lbl_8034730C;
extern s32 lbl_80347310;

s32 GetSheepWoolItem(void* self) {
    s32 value;

#ifdef AWL_HOST
    value = static_cast<CompanionData*>(self)->woolGrade.value;
#else
    value = Field<s32>(self, 0x14C);
#endif
    if (value < (s32)lbl_8034730C) {
        return 0x19;
    }
    if (value < (s32)lbl_80347310) {
        return 0x1A;
    }
    return 0x1B;
}
}
