#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp2/HybridPlant.h"
#endif

extern "C" {

#ifdef AWL_HOST
u8 IsHybridPlantTurnComplete(const Hybrid::Plant* self) { return self->turn.done; }
#else
u8 IsHybridPlantTurnComplete(const void* self) { return Field<u8>(self, 0x120); }
#endif

void ClearHybridDialogueSelection(void* self) {
    Field<u32>(self, 4) = 0x31;
    Field<u32>(self, 8) = 0x5E;
}

s32 IgnoreHybridPlantInteraction() { return 3; }

s32 fn_3_BE84() { return 0; }

s32 fn_3_BFD0() { return 0; }

s32 fn_3_C024() { return 0; }

s32 fn_3_C154() { return 0; }

s32 fn_3_C1F0() { return 0; }

s32 fn_3_C23C() { return 0; }

s32 fn_3_C294() { return 0; }

s32 fn_3_C344() { return 0; }

s32 fn_3_C34C() { return 0; }

s32 fn_3_C354() { return 0; }

void fn_3_C35C() {}

s32 fn_3_C3D0() { return 0; }

s32 fn_3_C470() { return 0; }

s32 fn_3_C500() { return 0; }

s32 fn_3_C5E4() { return 0; }

s32 fn_3_C680() { return 0; }

s32 fn_3_C710() { return 0; }

s32 fn_3_C718() { return 0; }

s32 fn_3_C86C() { return 0; }

s32 fn_3_C874() { return 0; }

s32 fn_3_CA50() { return 0; }

s32 fn_3_CB54() { return 0; }

s32 fn_3_CBF4() { return 0; }

s32 fn_3_CC24() { return 0; }

s32 fn_3_CC80() { return 0; }

s32 fn_3_CD20() { return 0; }

s32 fn_3_CDA4() { return 0; }

s32 fn_3_CE60() { return 0; }

s32 fn_3_CEF4() { return 0; }

s32 fn_3_CF58() { return 0; }

s32 fn_3_CFC8() { return 0; }

s32 fn_3_D074() { return 0; }

s32 fn_3_D0F0() { return 0; }

s32 fn_3_D34C() { return 0; }

s32 fn_3_D3C4() { return 0; }

s32 fn_3_D460() { return 0; }

s32 fn_3_D4BC() { return 0; }

s32 fn_3_D5A8() { return 0; }

s32 fn_3_D638() { return 0; }

s32 fn_3_D684() { return 0; }

s32 fn_3_D6E4() { return 0; }

s32 fn_3_D764() { return 0; }

s32 fn_3_D854() { return 0; }

s32 fn_3_D958() { return 0; }

s32 fn_3_D9A8() { return 0; }

s32 fn_3_DA54() { return 0; }

s32 fn_3_DAA4() { return 0; }

s32 fn_3_DB08() { return 0; }

s32 fn_3_DBA8() { return 0; }

s32 fn_3_DC24() { return 0; }

s32 fn_3_DC94() { return 0; }

s32 fn_3_DCE0() { return 0; }

s32 fn_3_DD58() { return 0; }

s32 fn_3_DE14() { return 0; }

s32 fn_3_DE74() { return 0; }

s32 fn_3_DEF4() { return 0; }

void ClearHybridMaskList(void* self) { Field<u32>(self, 4) = 0; }

} // extern "C"
