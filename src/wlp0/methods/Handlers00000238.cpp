#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void EnterMinigameWaitState(void*, s32);
void CreateWorldEffect(s32, s32, void*, void*, s32, s32, f32);
void PlaySoundEffect(s32, s32, s32);
extern s32 lbl_1_rodata_A0;
extern s32 unitZVector;
extern s32 gSoundManager;
extern s32 gEffectManager;

s32 DrawMinigameCamera(void* self) {
    reinterpret_cast<Method0<0x100, 0x68, void>*>(self)->Invoke();
    return 0;
}

void StartTombSuccessEffects(void* self) {
    void* value;

    CreateWorldEffect(gEffectManager, 0x11, &lbl_1_rodata_A0, &unitZVector, 0, 0, 0.0f);
    PlaySoundEffect(gSoundManager, 0xD8, 0);
    value = Field<void*>(self, 0x38);
    Field<s32>(value, 0x50) = 0x1770;
    EnterMinigameWaitState(value, 1);
}
}
