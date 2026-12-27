#include "game/Field.h"

extern "C" {

extern u32 lbl_80349330;

void ResetBaseShaderEffect() {}

void ApplyBaseShaderEffect() {}

void fn_801023D4() {}

void fn_801023D8() {}

bool CanCloseFinishedDialogue(const void* self) { return Field<u8>(self, 0x34) == 0; }

s32 HoldPausedMessagePlayback() { return 0; }

void SkipIdleChoiceMenuUpdate() {}

void SkipIdleChoiceMenuDraw() {}

u32 GetPagedItemMenuSelection(const void* self) { return Field<u32>(self, 4); }

u32 GetQuantityMenuValue(const void* self) { return Field<u32>(self, 0x10); }

bool IsQuantityMenuIdle(const void* self) { return Field<u32>(self, 0x50) == 0; }

s32 RejectPagedItemMenuOpen() { return 0; }

void SkipPagedItemMenuUpdate() {}

void SkipPagedItemMenuDraw() {}

s32 ReportPagedItemMenuNotIdle() { return 0; }

s32 RejectQuantityMenuOpen() { return 0; }

void SkipQuantityMenuUpdate() {}

void SkipQuantityMenuDraw() {}

s32 ReportPagedItemMenuIdle() { return 1; }

void StoreEventDialogueReply(u32 value) { lbl_80349330 = value; }

} // extern "C"
