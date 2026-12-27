#include "game/Field.h"

extern "C" {

extern f32 lbl_8034BBC4;

void EndAgcDrawPass() {}

void FinishAgcResourceDraw() {}

void ShowMenuFrame(void* self) { Field<u8>(self, 0x25) = 1; }

void HideMenuFrame(void* self) { Field<u8>(self, 0x25) = 0; }

void SetWindowAnimationDuration(void* self, u32 value) { Field<u32>(self, 0xC) = value; }

s32 StopMessageProbeAtGlyph() { return 1; }

void ResetMessageLineAdvance(void* self) { Field<f32>(self, 0x48) = lbl_8034BBC4; }

void StopScriptTask(void* self) { Field<u32>(self, 0x52C) = 0; }

s32 DrawScriptTask() { return 0; }

u8* GetSoundListener(u8* self) { return self + 0x84; }

void BindRouteMapData(void* self, u32 value) { Field<u32>(self, 4) = value; }

u32 GetRouteKeyCount(const void* self) { return Field<u32>(Field<void*>(self, 4), 0xC); }

void ConstructRouteLink(void* self) { Field<u8>(self, 0) = 0; }

void ClearPathScores(void* self) { Field<u32>(self, 4) = 0; }

void ClearPathEntries(void* self) {
    Field<u32>(self, 4) = 0;
    Field<u32>(self, 8) = 0;
}

void ClearPathNodeOffsets(void* self) {
    Field<u32>(self, 4) = 0;
    Field<u32>(self, 8) = 0;
}

} // extern "C"
