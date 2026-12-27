#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"
#include "game/FrameEvents.h"
#include "game/Motion.h"
#include "game/State.h"

struct ScreenFade;

#ifdef AWL_HOST
#include "wlp2/HybridPlant.h"
typedef Hybrid::Plant HybridPlant;
typedef Hybrid::Result HybridCrossingResult;
#else
struct HybridMessage {
    virtual ~HybridMessage();
    u32 length;
    u8* data;
};

struct HybridCrossingResult {
    HybridMessage text;
    s32 first, second, item, type;
    s32 field1C;
    s16 field20;
    bool field22, discovered;
};

struct HybridCharacter {
    u8 field00[0x54];
    u8 animation[0xD0];
};

struct HybridPlant;
extern "C" s32 EnterHybridPlantState(HybridPlant*, s32);

struct HybridPlant {
    enum State { Idle = 1, ReturnParents = 0x12 };

    u8 field00[0xBC];
    HybridCharacter* character;
    s32 selector;
    Vec location, direction;
    s32 state;
    s32 step;
    u8 fieldE4[0x138 - 0xE4];
    HybridCrossingResult result;

    void Enter(State next) {
        EnterHybridPlantState(this, next);
    }
};
#endif

extern "C" {
#ifdef AWL_HOST
s32 EnterHybridPlantState(HybridPlant*, s32);
s32 ShowHybridCropMessage(HybridPlant*, HybridCrossingResult*);
u8 IsCurrentMotionFinished(const MotionSequence*);
#else
s32 ShowHybridCropMessage(HybridPlant*, HybridMessage*);
const MotionStep* SelectHiActorMotion(void*, s32, s32);
void PlayActorMotionSequence(HybridCharacter*, const MotionStep*);
u8 IsCurrentMotionFinished(const void*);
#endif
u8 IsHybridMessageWindowIdle();
void PrepareHybridCrossingFailureMessage(HybridPlant*, HybridCrossingResult*, s32);
bool IsHybridCrossingDaytime();
bool RollScaledFirstGenerationHybrid(u32, u32, f32);
bool RollScaledStandardHybridRule(u32, u32, f32);
void StartScreenFadeBetweenColors(ScreenFade*, GXColor, GXColor, f32, bool, bool);
extern ScreenFade* gScreenEffectsAlias;
extern GameClock* gClockAlias;
extern GXColor lbl_3_rodata_16B4;
extern GXColor lbl_3_rodata_16B8;

s32 FinishAlternateHybridIdle(HybridPlant* self, StateEvent*) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&self->character->playback)) {
        EnterHybridPlantState(self, 1);
#else
    if (IsCurrentMotionFinished(self->character->animation) == 1) {
        self->Enter(HybridPlant::Idle);
#endif
    }
    return 0;
}

void StartHybridCropNamingFade(HybridPlant*) {
    gClockAlias->running = false;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, lbl_3_rodata_16B4, lbl_3_rodata_16B8, 1.0f, true, false);
}

s32 AdvanceHybridCrossingFailure(HybridPlant* self, StateEvent*) {
    if (IsHybridMessageWindowIdle()) {
        if (self->step == 0) {
            ++self->step;
            PrepareHybridCrossingFailureMessage(self, &self->result, self->step);
#ifdef AWL_HOST
            ShowHybridCropMessage(self, &self->result);
            self->Play(1, 0);
        } else {
            EnterHybridPlantState(self, 0x12);
#else
            ShowHybridCropMessage(self, &self->result.text);
            PlayActorMotionSequence(self->character, SelectHiActorMotion(&self->selector, 1, 0));
        } else {
            self->Enter(HybridPlant::ReturnParents);
#endif
        }
    }
    return 0;
}

bool RollStandardHybridRule(u32 quality, u32 points) {
    return RollScaledStandardHybridRule(quality, points, 1.0f);
}

bool RollFirstGenerationHybrid(u32 quality, u32 points) {
    return RollScaledFirstGenerationHybrid(quality, points, 1.0f);
}

bool MatchesHybridSpecies59(u16 first, u16 second) {
    s32 flags = first | second;
    bool matches = false;
    if ((flags & 0x920) == 0x920 && (flags & 0x1400) && !IsHybridCrossingDaytime()) {
        matches = true;
    }
    return matches;
}

bool MatchesHybridSpecies60(u16 first, u16 second) {
    s32 flags = first | second;
    bool matches = false;
    if ((flags & 0x920) == 0x920 && (flags & 0x1400) && IsHybridCrossingDaytime()) {
        matches = true;
    }
    return matches;
}
}
