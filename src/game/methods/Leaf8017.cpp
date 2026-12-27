#include "game/Field.h"

extern "C" {

extern f32 lbl_8034B9A0;

void GetFishingTaskTargetId(void*, void* out) {
    Field<u32>(out, 0) = 0x33;
    Field<u32>(out, 4) = -1;
}

void EnterFishingActorIdleState(void* self) { Field<u32>(self, 0x26C) = 0; }

s32 fn_80170C88() { return 0; }

s32 fn_80170C90() { return 0; }

s32 fn_80170C98() { return 0; }

s32 fn_80170F40() { return 0; }

s32 fn_8017108C() { return 0; }

void BeginFishingBobberDrift(void* self) {
    Field<u32>(self, 0x26C) = 1;
    Field<u32>(self, 0x310) = 0;
}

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

void EnterFishingActorHiddenState(void* self) { Field<u32>(self, 0x26C) = 0; }

s32 fn_80171C80() { return 0; }

s32 fn_80171C88() { return 0; }

s32 fn_80171C90() { return 0; }

f32 GetFishingCastDistance() { return lbl_8034B9A0; }

void SetFishingCatchView(void* self) { Field<u32>(Field<void*>(self, 0x4C), 0x104) = 2; }

void SetFishingReelView(void* self) { Field<u32>(Field<void*>(self, 0x4C), 0x104) = 1; }

void ActivateFishingSession(void* self) { Field<u8>(Field<void*>(self, 0x4C), 0x14) = 1; }

s32 fn_80174288() { return 1; }

s32 fn_801745E8() { return 1; }

void fn_801745F0() {}

void fn_80174714() {}

s32 fn_80174718() { return 1; }

s32 fn_80174720() { return 1; }

s32 fn_80174810() { return 1; }

s32 fn_801749EC() { return 1; }

u8* GetPreloadedWaterBumpTexture(u8* self) { return self + 0x3C; }

void ClearSceneTaskRestriction(void* self) { Field<u8>(self, 0x79) = 0; }

void IgnoreSceneTaskUnlink() {}

s32 TickSceneController() { return 0; }

s32 EndSceneControllerUpdate() { return 0; }

u32 GetArenaBlockAddress(const void* self) { return Field<u32>(self, 0); }

void SetOrbitCameraBoundsEnabled(void* self, u8 value) { Field<u8>(self, 0x99) = value; }

u8* GetOrbitCameraView(u8* self) { return self + 0x50; }

u8* GetOrbitCameraPosition(u8* self) { return self + 0x80; }

u8 IsCurrentMotionFinished(const void* self) { return Field<u8>(self, 0x20); }

s32 RequiresMotionCompletion(const void* self) { return Field<u8>(self, 0x21); }

void SetMotionSequenceCycleLimit(void* self, u32 value) { Field<u32>(self, 0x28) = value; }

u32 GetMotionStepAction(const void* self) { return Field<u32>(Field<void*>(self, 0), 8); }

} // extern "C"
