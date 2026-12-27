#include "game/Field.h"

extern "C" {
void InitializeHybridDialogue(void*, void*);
void ShowHybridDialogueMessage(void*, void*);
void ShowHybridCropMessage(void*, void*);
u8 UpdateHybridDialogue(void*, void*);
void FormatHybridCropInspection(void*, void*);
u32 SelectHiActorMotion(void*, u32, u32);
void PlayActorMotionSequence(u32, u32);
u32 NextRandomWord();
extern u32 lbl_3_data_43C8;
extern u32 lbl_3_data_43CC;
extern u32 lbl_3_data_43D0;
extern u32 lbl_3_data_43D4;
extern u32 lbl_3_data_44E0;
extern u32 lbl_3_data_44E4;
extern void* gSaveGame;
extern u8* gClockAlias;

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

u32 RollHybridPercent() {
    return NextRandomWord() % 100;
}
}
