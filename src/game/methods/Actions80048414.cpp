#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/states/ObjectSyosakuState.h"

struct DialogTask;
struct FishingManager;
struct PlayerStatus;

extern "C" {
s32 ChangePlayerState(ObjectSyosakuState*, s32);
void DisableFishingManager(FishingManager*);
extern FishingManager* gFishingManager;
extern DialogTask* gDialogTask;
extern GameClock* gClockAlias;

void FinishFishingCatchMessage(ObjectSyosakuState* self) {
    if (Field<s32>(gDialogTask, 0x48) == 0) {
        gClockAlias->running = true;
        DisableFishingManager(gFishingManager);
        ChangePlayerState(self, 0);
    }
}

u32 CalculateDreamFrames(PlayerStatus*, u32 sleepSeconds) {
    if (sleepSeconds < 3600) {
        return 0;
    }
    if (sleepSeconds < 7200) {
        return 60;
    }
    return sleepSeconds * 3000 / 360000;
}
}
