#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/ScreenEffect.h"

extern "C" {
extern const GXColor actionHoldStart, actionHoldBlack;

void StartPlayerMenuFade() {
    gScreenEffects->fade.Start(actionHoldStart, actionHoldBlack, 1.0f, true, false);
    gClock->running = false;
}
}
#else
#include "game/Field.h"

struct GameClock;
struct ScreenFade;

extern "C" {
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
extern ScreenFade* gScreenEffectsAlias;
extern GameClock* gClockAlias;
extern u32 lbl_8034A20C;
extern u32 lbl_8034CC74;

void StartPlayerMenuFade() {
    u32 from;
    u32 to = lbl_8034A20C;
    from = lbl_8034CC74;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
    Field<bool>(gClockAlias, 8) = false;
}
}
#endif
