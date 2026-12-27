#include "game/Field.h"

extern "C" {

s32 fn_3_20024() { return 0; }

s32 fn_3_20078() { return 0; }

s32 IgnoreRoomCharacterInteraction() { return 3; }

void GetRoomPropInteractionIds(void*, void* out) {
    Field<u32>(out, 0) = 0x32;
    Field<u32>(out, 4) = 0x31;
}

s32 fn_3_2101C() { return 0; }

s32 fn_3_21024() { return 0; }

s32 fn_3_2102C() { return 0; }

void fn_3_21034() {}

s32 fn_3_21038() { return 0; }

s32 fn_3_21040() { return 0; }

s32 fn_3_21048() { return 0; }

s32 fn_3_21098() { return 0; }

s32 fn_3_21108() { return 0; }

void fn_3_21110() {}

s32 fn_3_21114() { return 0; }

s32 fn_3_2111C() { return 0; }

s32 IgnoreRoomPropInteraction() { return 3; }

} // extern "C"
