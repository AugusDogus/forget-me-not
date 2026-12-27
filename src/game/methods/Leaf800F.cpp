#include "game/Field.h"
#include "game/RucksackNavigation.h"

extern "C" {

u8* GetClippedLabelFramePass(u8* self) { return self + 0x258; }

u8* GetCounterLabelTextPass(u8* self) { return self + 0x78; }

u8* GetSplitLabelTextPass(u8* self) { return self + 0xD8; }

u8* GetMoneyCounterTextPass(u8* self) { return self + 0x134; }

u8* GetMoneyCounterMarkerPass(u8* self) { return self + 0x118; }

u8* GetNumberCounterTextPass(u8* self) { return self + 0x90; }

u8* GetNumberCounterMarkerPass(u8* self) { return self + 0x74; }

u8* GetClockLabelTextPass(u8* self) { return self + 0x1E8; }

u8* GetModelPreviewBackgroundPass(u8* self) { return self + 0x38; }

void SetModelPreviewDepth(void* self, f32 value) { Field<f32>(self, 0xB4) = value; }

u8* GetMenuTabMarkerPass(u8* self) { return self + 0x68; }

u8* GetNumberPickerTextPass(u8* self) { return self + 0x554; }

u8* GetNumberPickerMarkerPass(u8* self) { return self + 0x538; }

u8* GetSpinnerTextPass(u8* self) { return self + 0x1D8; }

u8* GetSpinnerMarkerPass(u8* self) { return self + 0x1BC; }

u8* GetListMenuTextPass(u8* self) { return self + 0x318; }

u8* GetListMenuMarkerPass(u8* self) { return self + 0x2FC; }

u8* GetListMenuFramePass(u8* self) { return self + 0x2E0; }

u8* GetIconGaugeFramePass(u8* self) { return self + 0x1AEC; }

void IgnorePairLabelPositionChange() {}

void IgnorePairLabelPositionQuery() {}

s32 DrawRucksackMenuHook() { return 0; }

void MarkRucksackClosing(void* self) { Field<u8>(self, 0x5498) = 1; }

void IgnoreRucksackAction(void*, RucksackButton*) {}

void IgnoreRucksackFocus(void*, void*, bool) {}

void OnRucksackMenuClose() {}

void FinishRucksackMessageRequest() {}

void FinishRucksackMessageClear() {}

s32 DrawMapMenuHook() { return 0; }

void ActivateMapMenuInput(void* self) { Field<u32>(self, 0xD1C) = 3; }

void OnMapMenuDialogClose() {}

void SetMapLampPalette(void* self, u32 value) { Field<u32>(self, 0x54) = value; }

s32 SkipMapLampDraw() { return 0; }

u32 GetTextBufferData(const void* self) { return Field<u32>(self, 8); }

u32 GetConstTextBufferData(const void* self) { return Field<u32>(self, 8); }

} // extern "C"
