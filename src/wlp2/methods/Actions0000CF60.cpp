#include "game/Field.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "wlp2/HybridPlant.h"

extern "C" {
s32 ShowHybridCropMessage(Hybrid::Plant*, Hybrid::Result*);
void FormatHybridCrossingResult(Hybrid::Plant*, Hybrid::Result&);
void PrepareHybridCrossingFailureMessage(Hybrid::Plant*, Hybrid::Result*, s32);
void PrepareHybridInspectionRejection(Hybrid::Plant*, Hybrid::Message*);

void ShowHybridCrossingResult(Hybrid::Plant* self) {
    gClock->running = false;
    FormatHybridCrossingResult(self, self->result);
    ShowHybridCropMessage(self, &self->result);
    self->Play(1, 0);
}

void ShowHybridCrossingFailure(Hybrid::Plant* self) {
    gClock->running = false;
    self->step = 0;
    PrepareHybridCrossingFailureMessage(self, &self->result, self->step);
    ShowHybridCropMessage(self, &self->result);
    self->Play(1, 0);
}

void ShowHybridInspectionRejection(Hybrid::Plant* self) {
    gClock->running = false;
    PrepareHybridInspectionRejection(self, &self->result.text);
    ShowHybridCropMessage(self, &self->result);
    self->Play(1, 0);
}
}
#else
extern "C" {
void ShowHybridCropMessage(void*, void*);
void FormatHybridCrossingResult(void*, void*);
void PrepareHybridCrossingFailureMessage(void*, void*, s32);
void PrepareHybridInspectionRejection(void*, void*);
s32 SelectHiActorMotion(void*, s32, s32);
void PlayActorMotionSequence(s32, s32);
extern u8* gClockAlias;

void ShowHybridCrossingResult(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    FormatHybridCrossingResult(self, self + 0x138);
    ShowHybridCropMessage(self, self + 0x138);
    PlayActorMotionSequence(Field<s32>(self, 0xBC), SelectHiActorMotion(self + 0xC0, 1, 0));
}

void ShowHybridCrossingFailure(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    Field<s32>(self, 0xE0) = 0;
    PrepareHybridCrossingFailureMessage(self, self + 0x138, Field<s32>(self, 0xE0));
    ShowHybridCropMessage(self, self + 0x138);
    PlayActorMotionSequence(Field<s32>(self, 0xBC), SelectHiActorMotion(self + 0xC0, 1, 0));
}

void ShowHybridInspectionRejection(u8* self) {
    Field<s8>(gClockAlias, 8) = 0;
    PrepareHybridInspectionRejection(self, self + 0x138);
    ShowHybridCropMessage(self, self + 0x138);
    PlayActorMotionSequence(Field<s32>(self, 0xBC), SelectHiActorMotion(self + 0xC0, 1, 0));
}
}
#endif
