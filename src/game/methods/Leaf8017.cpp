#include "game/Field.h"
#include "game/MotionSequence.h"
#ifdef AWL_HOST
#include "game/Preload.h"
#include "game/FishingManager.h"
#include "game/FishingSession.h"
#include "game/Scene.h"
#endif

extern "C" {

extern f32 lbl_8034B9A0;

void GetFishingTaskTargetId(void*, void* out) {
    Field<u32>(out, 0) = 0x33;
    Field<u32>(out, 4) = -1;
}

#ifdef AWL_HOST
void EnterFishingActorIdleState(FishingTask* self) { self->mode = 0; }
#else
void EnterFishingActorIdleState(void* self) { Field<u32>(self, 0x26C) = 0; }
#endif

s32 fn_80170C88() { return 0; }

s32 fn_80170C90() { return 0; }

s32 fn_80170C98() { return 0; }

s32 fn_80170F40() { return 0; }

s32 fn_8017108C() { return 0; }

#ifdef AWL_HOST
void BeginFishingBobberDrift(FishingTask* self) {
    self->mode = 1;
    self->phase = 0;
}
#else
void BeginFishingBobberDrift(void* self) {
    Field<u32>(self, 0x26C) = 1;
    Field<u32>(self, 0x310) = 0;
}
#endif

s32 fn_80171234() { return 0; }

s32 fn_8017123C() { return 0; }

s32 fn_80171380() { return 0; }

s32 fn_801715F8() { return 0; }

s32 fn_801718EC() { return 0; }

s32 fn_801718F4() { return 0; }

s32 fn_80171AA8() { return 0; }

s32 fn_80171AB0() { return 0; }

s32 fn_80171C64() { return 0; }

s32 fn_80171C6C() { return 0; }

#ifdef AWL_HOST
void EnterFishingActorHiddenState(FishingTask* self) { self->mode = 0; }
#else
void EnterFishingActorHiddenState(void* self) { Field<u32>(self, 0x26C) = 0; }
#endif

s32 fn_80171C80() { return 0; }

s32 fn_80171C88() { return 0; }

s32 fn_80171C90() { return 0; }

f32 GetFishingCastDistance() { return lbl_8034B9A0; }

#ifdef AWL_HOST
void SetFishingCatchView(FishingManager* self) { self->view->mode = 2; }
void SetFishingReelView(FishingManager* self) { self->view->mode = 1; }
#else
void SetFishingCatchView(void* self) { Field<u32>(Field<void*>(self, 0x4C), 0x104) = 2; }

void SetFishingReelView(void* self) { Field<u32>(Field<void*>(self, 0x4C), 0x104) = 1; }
#endif

#ifdef AWL_HOST
void ActivateFishingSession(FishingSession* self) { self->current->active = true; }
#else
void ActivateFishingSession(void* self) { Field<u8>(Field<void*>(self, 0x4C), 0x14) = 1; }
#endif

s32 fn_80174288() { return 1; }

s32 fn_801745E8() { return 1; }

void fn_801745F0() {}

void fn_80174714() {}

s32 fn_80174718() { return 1; }

s32 fn_80174720() { return 1; }

s32 fn_80174810() { return 1; }

s32 fn_801749EC() { return 1; }

#ifdef AWL_HOST
PreloadTexture* GetPreloadedWaterBumpTexture(PreloadManager* self) { return &self->texture; }
#else
u8* GetPreloadedWaterBumpTexture(u8* self) { return self + 0x3C; }
#endif

#ifdef AWL_HOST
void ClearSceneTaskRestriction(SceneController* self) { self->restrictTasks = false; }
#else
void ClearSceneTaskRestriction(void* self) { Field<u8>(self, 0x79) = 0; }
#endif

void IgnoreSceneTaskUnlink() {}

s32 TickSceneController() { return 0; }

s32 EndSceneControllerUpdate() { return 0; }

u32 GetArenaBlockAddress(const void* self) { return Field<u32>(self, 0); }

void SetOrbitCameraBoundsEnabled(void* self, u8 value) { Field<u8>(self, 0x99) = value; }

u8* GetOrbitCameraView(u8* self) { return self + 0x50; }

u8* GetOrbitCameraPosition(u8* self) { return self + 0x80; }

u8 IsCurrentMotionFinished(const MotionSequence* self) { return self->finished; }

s32 RequiresMotionCompletion(const MotionSequence* self) { return self->flag21; }

void SetMotionSequenceCycleLimit(MotionSequence* self, u32 value) { self->cycles = value; }

u32 GetMotionStepAction(const MotionSequence* self) { return self->current->action; }

} // extern "C"
