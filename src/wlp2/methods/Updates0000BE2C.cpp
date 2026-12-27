#include "game/Field.h"
#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "wlp2/HybridPlant.h"
#endif

extern "C" {
#ifdef AWL_HOST
s32 EnterHybridPlantState(Hybrid::Plant*, s32);
u8 IsCurrentMotionFinished(const MotionSequence*);
s32 RequiresMotionCompletion(const MotionSequence*);
#else
void EnterHybridPlantState(void*, s32);
s32 SelectHiActorMotion(void*, s32, s32);
void PlayActorMotionSequence(s32, s32);
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
extern u8* gClockAlias;
#endif
u32 NextRandomWord();
extern s32 lbl_3_data_43B8;
extern s32 lbl_3_data_43BC;
extern s32 lbl_3_data_43C0;
extern s32 lbl_3_data_43C4;

#ifdef AWL_HOST
void InitializeHybridPlantPose(Hybrid::Plant* self) {
    self->Play(0, 0);
    gClock->running = false;
}

s32 UpdateHybridPlantIdle(Hybrid::Plant* self) {
    s32 value;
    s32 value2;
    ++self->step;
    const MotionSequence* playback = &self->character->playback;
    if (!IsCurrentMotionFinished(playback) && RequiresMotionCompletion(playback)) {
        return 0;
    }
    if (self->step >= 0x96) {
#else
void InitializeHybridPlantPose(u8* self) {
    PlayActorMotionSequence(Field<s32>(self, 0xBC), SelectHiActorMotion(self + 0xC0, 0, 0));
    Field<s8>(gClockAlias, 8) = 0;
}

s32 UpdateHybridPlantIdle(u8* self) {
    s32 value;
    s32 value2;

    Field<s32>(self, 0xE0) = (s32)(Field<s32>(self, 0xE0) + 1);
    if ((IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54) == 0) &&
        (RequiresMotionCompletion(Field<s32>(self, 0xBC) + 0x54) != 0)) {
        return 0;
    }
    if (Field<s32>(self, 0xE0) >= 0x96) {
#endif
        value = lbl_3_data_43B8;
        if ((s32)(value + (NextRandomWord() % ((lbl_3_data_43BC - value) + 1))) >= 0x50) {
            EnterHybridPlantState(self, 3);
        } else {
            value2 = lbl_3_data_43C0;
            if ((s32)(value2 + (NextRandomWord() % ((lbl_3_data_43C4 - value2) + 1))) >= 0x50) {
                EnterHybridPlantState(self, 2);
            } else {
#ifdef AWL_HOST
                self->Play(0, 0);
                self->step = 0;
#else
                PlayActorMotionSequence(Field<s32>(self, 0xBC), SelectHiActorMotion(self + 0xC0, 0, 0));
                Field<s32>(self, 0xE0) = 0;
#endif
            }
        }
    }
    return 0;
}
}
