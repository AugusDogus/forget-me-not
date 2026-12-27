#include "game/Field.h"

struct SceneBoard;

extern "C" {

s32 DrawMinigameOverlay() { return 0; }

s32 IgnoreIdleMinigameTimerEvent() { return 0; }

s32 IgnorePausedMinigameTimerEvent() { return 0; }

s32 IgnoreFinishedMinigameTimerEvent() { return 0; }

s32 IgnoreIdleMinigameWaitEvent() { return 0; }

void fn_1_180C() {}

s32 fn_1_1810() { return 0; }

void fn_1_1818() {}

s32 fn_1_181C() { return 0; }

s32 DefaultMinigameLateUpdate() { return 0; }

s32 DefaultMinigameTaskDraw() { return 0; }

s32 DefaultMinigameEndUpdate() { return 0; }

s32 DefaultMinigameTaskTick() { return 0; }

void fn_1_2384() {}

s32 TickMinigameCamera() { return 0; }

s32 EndMinigameCameraUpdate() { return 0; }

void fn_1_401C() {}

void fn_1_4020() {}

s32 DefaultMinigameSceneUpdate() { return 0; }

void AfterBoardSceneEvent(SceneBoard*) {}

s32 fn_1_5160() { return 0; }

void fn_1_6A6C() {}

} // extern "C"
