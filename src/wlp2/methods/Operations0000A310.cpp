#include "game/Field.h"
#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
#endif

extern "C" {
#ifdef AWL_HOST
s32 InitializeHybridDialogue(Hybrid::Plant*, Hybrid::Choice*);
s32 ShowHybridDialogueMessage(Hybrid::Plant*, Hybrid::Choice*);
s32 ShowHybridCropMessage(Hybrid::Plant*, Hybrid::Result*);
bool UpdateHybridDialogue(Hybrid::Plant*, Hybrid::Choice*);
void FormatHybridCropInspection(Hybrid::Plant*, Hybrid::Result&);
#else
void InitializeHybridDialogue(void*, void*);
void ShowHybridDialogueMessage(void*, void*);
void ShowHybridCropMessage(void*, void*);
u8 UpdateHybridDialogue(void*, void*);
void FormatHybridCropInspection(void*, void*);
u32 SelectHiActorMotion(void*, u32, u32);
void PlayActorMotionSequence(u32, u32);
extern void* gSaveGame;
extern u8* gClockAlias;
#endif
u32 NextRandomWord();
extern u32 lbl_3_data_43C8;
extern u32 lbl_3_data_43CC;
extern u32 lbl_3_data_43D0;
extern u32 lbl_3_data_43D4;
extern u32 lbl_3_data_44E0;
extern u32 lbl_3_data_44E4;

#ifdef AWL_HOST
bool HasReachedHybridInspectionThreshold() {
    return gSaveGame->cropLedger.fourth.value >= 10;
}

static inline void PlayDialogueMotion(Hybrid::Plant* self, u32 low, u32 high) {
    self->Play(1, low + NextRandomWord() % (high - low + 1));
}

void OpenHybridPlantDialogue(Hybrid::Plant* self) {
    gClock->running = false;
    InitializeHybridDialogue(self, &self->choice);
    ShowHybridDialogueMessage(self, &self->choice);
    PlayDialogueMotion(self, lbl_3_data_43C8, lbl_3_data_43CC);
}

u32 UpdateHybridPlantDialogue(Hybrid::Plant* self) {
    if (UpdateHybridDialogue(self, &self->choice)) {
        PlayDialogueMotion(self, lbl_3_data_43D0, lbl_3_data_43D4);
    }
    return 0;
}

void ShowHybridInspectionResult(Hybrid::Plant* self) {
    gClock->running = false;
    FormatHybridCropInspection(self, self->result);
    ShowHybridCropMessage(self, &self->result);
    PlayDialogueMotion(self, lbl_3_data_44E0, lbl_3_data_44E4);
}
#else
bool HasReachedHybridInspectionThreshold() {
    return 0xA <= Field<s32>(gSaveGame, 0x14BE8);
}

void OpenHybridPlantDialogue(u8* self) {
    u32 value;

    Field<s8>(gClockAlias, 8) = 0;
    InitializeHybridDialogue(self, self + 0x124);
    ShowHybridDialogueMessage(self, self + 0x124);
    value = lbl_3_data_43C8;
    PlayActorMotionSequence(
        Field<u32>(self, 0xBC),
        SelectHiActorMotion(self + 0xC0, 1, value + (NextRandomWord() % ((lbl_3_data_43CC - value) + 1))));
}

u32 UpdateHybridPlantDialogue(u8* self) {
    u32 value;

    if (UpdateHybridDialogue(self, self + 0x124) != 0) {
        value = lbl_3_data_43D0;
        PlayActorMotionSequence(
            Field<u32>(self, 0xBC),
            SelectHiActorMotion(self + 0xC0, 1, value + (NextRandomWord() % ((lbl_3_data_43D4 - value) + 1))));
    }
    return 0;
}

void ShowHybridInspectionResult(u8* self) {
    u32 value;

    Field<s8>(gClockAlias, 8) = 0;
    FormatHybridCropInspection(self, self + 0x138);
    ShowHybridCropMessage(self, self + 0x138);
    value = lbl_3_data_44E0;
    PlayActorMotionSequence(
        Field<u32>(self, 0xBC),
        SelectHiActorMotion(self + 0xC0, 1, value + (NextRandomWord() % ((lbl_3_data_44E4 - value) + 1))));
}

#endif
u32 RollHybridPercent() {
    return NextRandomWord() % 100;
}
}
