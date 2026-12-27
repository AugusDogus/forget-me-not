#include "game/FishingSession.h"
#include "game/FrameEvents.h"
#include "game/ScreenEffect.h"
#include "game/states/ObjectSyosakuState.h"

extern "C" {
s32 ChangePlayerState(ObjectSyosakuState*, s32);
void RestoreFishingSessionCamera(FishingSession*);
bool IsScreenFading(const ScreenFade*);
extern FishingSession* gFishingSessionAlias;
extern ScreenEffectTask* gScreenEffectsAlias;
extern GameClock* gClockAlias;

void PollFishingReturnFadeOut(ObjectSyosakuState* player, StateEvent*) {
    if (!IsScreenFading(&gScreenEffectsAlias->fade)) {
        ChangePlayerState(player, 0xF1);
    }
}

void FinishFishingSessionReturn(ObjectSyosakuState* player, StateEvent*) {
    if (!IsScreenFading(&gScreenEffectsAlias->fade)) {
        gClockAlias->running = true;
        RestoreFishingSessionCamera(gFishingSessionAlias);
        ChangePlayerState(player, 0);
    }
}
}
