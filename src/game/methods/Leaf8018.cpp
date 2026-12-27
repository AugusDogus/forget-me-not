#ifdef AWL_HOST
#include "game/ScriptState.h"
#include "game/RouteSearch.h"
#endif
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/AgcWindow.h"
#include "game/DialogText.h"
#endif

extern "C" {

extern f32 lbl_8034BBC4;

void EndAgcDrawPass() {}

void FinishAgcResourceDraw() {}

#ifdef AWL_HOST
void ShowMenuFrame(AgcWindow* self) { self->visible = true; }

void HideMenuFrame(AgcWindow* self) { self->visible = false; }
#else
void ShowMenuFrame(void* self) { Field<u8>(self, 0x25) = 1; }

void HideMenuFrame(void* self) { Field<u8>(self, 0x25) = 0; }
#endif

void SetWindowAnimationDuration(void* self, u32 value) { Field<u32>(self, 0xC) = value; }

s32 StopMessageProbeAtGlyph() { return 1; }

#ifdef AWL_HOST
void ResetMessageLineAdvance(DialogText* self) { self->offset = 0.0f; }
#else
void ResetMessageLineAdvance(void* self) { Field<f32>(self, 0x48) = lbl_8034BBC4; }
#endif

#ifdef AWL_HOST
void StopScriptTask(ScriptTask* self) { self->status = 0; }
#else
void StopScriptTask(void* self) { Field<u32>(self, 0x52C) = 0; }
#endif

s32 DrawScriptTask() { return 0; }

#ifndef AWL_HOST
u8* GetSoundListener(u8* self) { return self + 0x84; }
#endif

#ifdef AWL_HOST
void BindRouteMapData(IdMapController* self, const IdResource* value) { self->resource = value; }

u32 GetRouteKeyCount(const IdMapController* self) { return self->resource->count; }
#else
void BindRouteMapData(void* self, u32 value) { Field<u32>(self, 4) = value; }

u32 GetRouteKeyCount(const void* self) { return Field<u32>(Field<void*>(self, 4), 0xC); }
#endif

void ConstructRouteLink(void* self) { Field<u8>(self, 0) = 0; }

#ifdef AWL_HOST
void ClearPathScores(PathScoreList* self) { self->count = 0; }

void ClearPathEntries(RouteQueue* self) { self->Reset(); }

void ClearPathNodeOffsets(PathBlocks<u32>* self) { self->Reset(); }
#else
void ClearPathScores(void* self) { Field<u32>(self, 4) = 0; }

void ClearPathEntries(void* self) {
    Field<u32>(self, 4) = 0;
    Field<u32>(self, 8) = 0;
}

void ClearPathNodeOffsets(void* self) {
    Field<u32>(self, 4) = 0;
    Field<u32>(self, 8) = 0;
}
#endif

} // extern "C"
