#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp0/MiniCostume.h"

extern "C" s32 HandleDefaultMiniActorEvent();
extern "C" void ClearMiniActorPrompt(void*, void*);
s32 ActorIds::Handle(void*) { return HandleDefaultMiniActorEvent(); }
void ActorIdentity::Describe(void* out) { ClearMiniActorPrompt(this, out); }
#endif

struct SceneDrink;

extern "C" {

void AfterDrinkSceneEvent(SceneDrink*) {}

void fn_1_BAA4(void* self) { Field<u32>(self, 0xC4) = Field<u32>(self, 0xBC); }

s32 fn_1_BAB0() { return 0; }

s32 HoldPausedTombPlayer() { return 0; }

void BeginTombPlayerResume(void* self) { Field<u32>(self, 0xC4) = Field<u32>(self, 0xBC); }

void HideTombGhost(void* self) { Field<u32>(self, 0x50) = 0; }

s32 fn_1_CEE4() { return 0; }

void StartTombGhostFadeIn(void* self) {
    Field<u32>(self, 0x60) = 0;
    Field<u32>(self, 0x50) = 1;
}

void StartTombGhostFadeOut(void* self) {
    Field<u32>(self, 0x60) = 0;
    Field<u32>(self, 0x50) = 1;
}

void MarkTombGhostVisible(void* self) { Field<u32>(self, 0x50) = 1; }

s32 fn_1_D038() { return 0; }

void HoldTombGhostForDialogue(void* self) { Field<u32>(self, 0x50) = 1; }

s32 fn_1_D04C() { return 0; }

void ClearMiniActorPrompt(void*, void* out) {
    Field<u32>(out, 0) = -1;
    Field<u32>(out, 4) = -1;
}

s32 HandleDefaultMiniActorEvent() { return 0; }

void SaveBoardPlayerStateForPause(void* self) { Field<u32>(self, 0xC0) = Field<u32>(self, 0xC4); }

s32 fn_1_E3E4() { return 0; }

void fn_1_E3EC() {}

s32 fn_1_E3F0() { return 0; }

u32 GetDrinkPlayerAction(const void* self) { return Field<u32>(self, 0xD0); }

s32 fn_1_EE5C() { return 0; }

s32 fn_1_EE7C() { return 0; }

void StartDrinkPlayerTilt(void* self) {
    Field<u32>(self, 0x22C) = 0;
    Field<u32>(self, 0xD0) = 3;
}

} // extern "C"
