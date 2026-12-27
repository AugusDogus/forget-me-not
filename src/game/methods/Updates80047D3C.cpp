#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/ScreenEffect.h"

extern "C" {
extern const GXColor actionPointFadeStart, actionPointFadeBlack;

void BeginDigsiteMenuFade() {
    gScreenEffects->fade.Start(actionPointFadeStart, actionPointFadeBlack, 1.0f, true, false);
    gClock->running = false;
}
}
#else
#include "game/Field.h"

struct GameClock;
struct ScreenFade;

extern "C" {
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
extern GameClock* gClockAlias;
extern ScreenFade* gScreenEffectsAlias;
extern u32 lbl_8034A320;
extern u32 lbl_8034CC90;

void BeginDigsiteMenuFade() {
    u32 startColor;
    u32 endColor;
    endColor = lbl_8034A320;
    startColor = lbl_8034CC90;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &startColor, &endColor, 1.0f, true, false);
    Field<bool>(gClockAlias, 8) = false; // Pause the game clock.
}
}
#endif
