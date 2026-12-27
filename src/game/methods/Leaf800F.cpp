#include "game/Field.h"
#include "game/RucksackNavigation.h"
#ifdef AWL_HOST
#include "game/IconGauge.h"
#include "game/MenuTab.h"
#include "game/ModelPreview.h"
#include "game/TextBuffer.h"
#endif

extern "C" {

#ifndef AWL_HOST
u8* GetClippedLabelFramePass(u8* self) { return self + 0x258; }
#endif

u8* GetCounterLabelTextPass(u8* self) { return self + 0x78; }

u8* GetSplitLabelTextPass(u8* self) { return self + 0xD8; }

u8* GetMoneyCounterTextPass(u8* self) { return self + 0x134; }

u8* GetMoneyCounterMarkerPass(u8* self) { return self + 0x118; }

u8* GetNumberCounterTextPass(u8* self) { return self + 0x90; }

u8* GetNumberCounterMarkerPass(u8* self) { return self + 0x74; }

u8* GetClockLabelTextPass(u8* self) { return self + 0x1E8; }

#ifdef AWL_HOST
DrawTask* GetModelPreviewBackgroundPass(ModelPreview* self) { return &self->background; }
void SetModelPreviewDepth(ModelPreview* self, f32 value) { self->depth = value; }
DrawTask* GetMenuTabMarkerPass(MenuTab* self) { return &self->draw; }
#else
u8* GetModelPreviewBackgroundPass(u8* self) { return self + 0x38; }

void SetModelPreviewDepth(void* self, f32 value) { Field<f32>(self, 0xB4) = value; }

u8* GetMenuTabMarkerPass(u8* self) { return self + 0x68; }
#endif

#ifdef AWL_HOST
DrawTask* GetNumberPickerTextPass(ConsoleElement* self) { return self->TextPass(); }
DrawTask* GetNumberPickerMarkerPass(ConsoleElement* self) { return self->MarkerPass(); }
#else
u8* GetNumberPickerTextPass(u8* self) { return self + 0x554; }

u8* GetNumberPickerMarkerPass(u8* self) { return self + 0x538; }
#endif

u8* GetSpinnerTextPass(u8* self) { return self + 0x1D8; }

u8* GetSpinnerMarkerPass(u8* self) { return self + 0x1BC; }

#ifdef AWL_HOST
DrawTask* GetListMenuTextPass(ConsoleElement* self) { return self->TextPass(); }
DrawTask* GetListMenuMarkerPass(ConsoleElement* self) { return self->MarkerPass(); }
DrawTask* GetListMenuFramePass(ConsoleElement* self) { return self->FramePass(); }
#else
u8* GetListMenuTextPass(u8* self) { return self + 0x318; }

u8* GetListMenuMarkerPass(u8* self) { return self + 0x2FC; }

u8* GetListMenuFramePass(u8* self) { return self + 0x2E0; }
#endif

#ifdef AWL_HOST
DrawTask* GetIconGaugeFramePass(IconGauge* self) { return &self->draw; }
#else
u8* GetIconGaugeFramePass(u8* self) { return self + 0x1AEC; }
#endif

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

#ifndef AWL_HOST
void ActivateMapMenuInput(void* self) { Field<u32>(self, 0xD1C) = 3; }
#endif

void OnMapMenuDialogClose() {}

#ifndef AWL_HOST
void SetMapLampPalette(void* self, u32 value) { Field<u32>(self, 0x54) = value; }
#endif

s32 SkipMapLampDraw() { return 0; }

#ifdef AWL_HOST
u8* GetTextBufferData(const TextBuffer* self) { return self->data; }

const u8* GetConstTextBufferData(const TextBuffer* self) { return self->data; }
#else
u32 GetTextBufferData(const void* self) { return Field<u32>(self, 8); }

u32 GetConstTextBufferData(const void* self) { return Field<u32>(self, 8); }
#endif

} // extern "C"
