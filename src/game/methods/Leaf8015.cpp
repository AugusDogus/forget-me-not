#include "game/Field.h"

extern "C" {

extern u32 lbl_80349450;

void BindMapMotionObjects(void*, u32 value) { lbl_80349450 = value; }

void SkipCommonFileUpdateCompletion() {}

void SelectFileUpdate(void* self, u32 value) { Field<u32>(self, 0x50) = value; }

void SkipFileUpdateBegin() {}

void SkipFileUpdateCompletion() {}

void SkipFileUpdateFinish() {}

s32 SkipFileUpdaterDraw() { return 0; }

u8 IsFileUpdateDone(const void* self) { return Field<u8>(self, 0x4C); }

s32 SkipWildlifeTaskTick() { return 0; }

s32 SkipWildlifeTaskEndUpdate() { return 0; }

s32 SkipWildlifeActorTick() { return 0; }

s32 SkipWildlifeActorEndUpdate() { return 0; }

} // extern "C"
