#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"
#include "game/FrameEvents.h"
#include "game/Motion.h"
#include "game/State.h"

struct ScreenFade;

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

extern "C" {
s32 ShowHybridCropMessage(HybridPlant*, HybridMessage*);
u8 IsHybridMessageWindowIdle();
void PrepareHybridCrossingFailureMessage(HybridPlant*, HybridCrossingResult*, s32);
bool IsHybridCrossingDaytime();
bool RollScaledFirstGenerationHybrid(u32, u32, f32);
bool RollScaledStandardHybridRule(u32, u32, f32);
const MotionStep* SelectHiActorMotion(void*, s32, s32);
void PlayActorMotionSequence(HybridCharacter*, const MotionStep*);
u8 IsCurrentMotionFinished(const void*);
void StartScreenFadeBetweenColors(ScreenFade*, GXColor, GXColor, f32, bool, bool);
extern ScreenFade* gScreenEffectsAlias;
extern GameClock* gClockAlias;
extern GXColor lbl_3_rodata_16B4;
extern GXColor lbl_3_rodata_16B8;

s32 FinishAlternateHybridIdle(HybridPlant* self, StateEvent*) {
    if (IsCurrentMotionFinished(self->character->animation) == 1) {
        self->Enter(HybridPlant::Idle);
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
            ShowHybridCropMessage(self, &self->result.text);
            PlayActorMotionSequence(self->character, SelectHiActorMotion(&self->selector, 1, 0));
        } else {
            self->Enter(HybridPlant::ReturnParents);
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
