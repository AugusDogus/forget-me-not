#include "game/Field.h"

extern "C" {

#ifdef AWL_HOST
struct MapObjects;
extern MapObjects* lbl_80349450;

void BindMapMotionObjects(void*, MapObjects* value) { lbl_80349450 = value; }
#else
extern u32 lbl_80349450;
void BindMapMotionObjects(void*, u32 value) { lbl_80349450 = value; }
#endif

void SkipCommonFileUpdateCompletion() {}

#ifndef AWL_HOST
void SelectFileUpdate(void* self, u32 value) { Field<u32>(self, 0x50) = value; }
#endif

void SkipFileUpdateBegin() {}

void SkipFileUpdateCompletion() {}

void SkipFileUpdateFinish() {}

s32 SkipFileUpdaterDraw() { return 0; }

#ifndef AWL_HOST
u8 IsFileUpdateDone(const void* self) { return Field<u8>(self, 0x4C); }
#endif

s32 SkipWildlifeTaskTick() { return 0; }

s32 SkipWildlifeTaskEndUpdate() { return 0; }

s32 SkipWildlifeActorTick() { return 0; }

s32 SkipWildlifeActorEndUpdate() { return 0; }

} // extern "C"
