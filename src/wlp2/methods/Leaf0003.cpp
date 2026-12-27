#include "game/Field.h"

extern "C" {

s32 IgnoreRoomFacilityInteraction() { return 3; }

s32 fn_3_18BA0() { return 0; }

s32 fn_3_18C44() { return 0; }

s32 fn_3_18CB0() { return 0; }

s32 fn_3_18CB8() { return 0; }

void ActivateRoomTelevisionMenu(void* self) { Field<u32>(self, 0x26C) = 3; }

void MarkRoomTelevisionFinished(void* self) { Field<u8>(self, 0x298) = 1; }

void OnRoomTelevisionMenuFinish() {}

void GetRoomCharacterInteractionIds(void*, void* out) {
    Field<u32>(out, 0) = 0x10;
    Field<u32>(out, 4) = 0xB;
}

s32 fn_3_1F9F8() { return 0; }

s32 fn_3_1FA4C() { return 0; }

s32 fn_3_1FAAC() { return 0; }

s32 fn_3_1FAB4() { return 0; }

s32 fn_3_1FABC() { return 0; }

s32 fn_3_1FBF4() { return 0; }

s32 fn_3_1FC74() { return 0; }

s32 fn_3_1FC7C() { return 0; }

s32 fn_3_1FDA8() { return 0; }

s32 fn_3_1FE08() { return 0; }

s32 fn_3_1FE5C() { return 0; }

s32 fn_3_1FEBC() { return 0; }

s32 fn_3_1FF10() { return 0; }

s32 fn_3_1FF70() { return 0; }

s32 fn_3_1FFC4() { return 0; }

} // extern "C"
