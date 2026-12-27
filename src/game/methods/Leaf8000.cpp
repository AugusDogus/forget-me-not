#include "game/Field.h"
#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#endif

extern "C" {

extern u8 lbl_80348FEC;

s32 fn_800083A4() { return 3; }

void fn_8000847C() {}

void fn_80008500() {}

s32 fn_80008504() { return 0; }

#ifdef AWL_HOST
s32 BeginMapItemBlink(MapItemEntity* self) {
    self->blinkFrames = 0x1E;
    return 0;
}
#else
void BeginMapItemBlink(void* self) { Field<u32>(self, 0xD8) = 0x1E; }
#endif

void fn_80008618() {}

void fn_8000861C() {}

s32 fn_80008620() { return 0; }

void fn_80008628() {}

void fn_8000862C() {}

s32 fn_80008630() { return 0; }

void fn_80008638() {}

void fn_8000863C() {}

s32 fn_800086A0() { return 0; }

void fn_800086A8() {}

void fn_80008F88() {}

void fn_80008F8C() {}

void fn_80008F90() {}

void fn_80008F94() {}

void fn_80008F98() {}

void fn_80008F9C() {}

void fn_80008FA0() {}

void fn_80008FA4() {}

void fn_80008FA8() {}

void fn_80008FAC() {}

void fn_80009010() {}

void fn_80009014() {}

void fn_80009274() {}

void fn_80009278() {}

void GetStoredItemTarget(void*, void* out) {
    Field<u32>(out, 0) = 0x1A;
    Field<u32>(out, 4) = 0x30;
}

void GetDefaultActorTarget(void*, void* out) {
    Field<u32>(out, 0) = -1;
    Field<u32>(out, 4) = -1;
}

s32 ReceiveDefaultActorMessage() { return 0; }

void ResetBaseScene() {}

void HandleDefaultTextNewLine() {}

void BlockSystemReset() { lbl_80348FEC = 1; }

void UnblockSystemReset() { lbl_80348FEC = 0; }

u32 GetSaveLinkId(const void* self) { return Field<u32>(self, 0x299EC); }

} // extern "C"
