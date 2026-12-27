#include "game/Field.h"
#include "game/CameraPreset.h"
#include "game/ScreenEffect.h"
#include "game/VectorMath.h"
#include "wlp0/states/SceneDrink.h"
#include "game/Scene.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "sdk/boot.h"
#include "wlp0/MiniCostume.h"
#include "wlp0/MiniScene.h"

typedef DrinkGuide DrinkParticipant;
#else
struct DrinkParticipant {
    u8 data[0x30];
    u8 transform[0x1C];
    Vec position;
    Vec direction;
    u8 reserved[0x58];
    s32 state;
};
#endif

extern "C" {
#ifdef AWL_HOST
extern const Vec drinkPlayerPosition, drinkHostPosition, drinkHostTarget;
extern CameraPreset drinkCamera, drinkCameraSide;
bool TryOpenMinigameDialogue(u32, s32);
bool IsMinigameDialogueIdle();
void SetMinigameDialogueName(s32, s32);
void SetDrinkPlayerExpression(DrinkPlayer*, s32);
s32 EnterDrinkPlayerState(DrinkPlayer*, s32);
s32 EnterDrinkGuideState(DrinkGuide*, s32);
u8 StopAllSoundEffects(SoundControl*);
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
extern const Vec drinkPlayerPosition, drinkHostPosition, lbl_1_rodata_174;
extern const CameraPreset lbl_1_data_B10, lbl_1_data_B54;
extern void* gSoundManager;
void TryOpenMinigameDialogue(s32, s32);
bool IsMinigameDialogueIdle();
void SetMinigameDialogueName(s32, s32);
void SetDrinkPlayerExpression(void*, s32);
void EnterDrinkPlayerState(void*, s32);
void EnterDrinkGuideState(void*, s32);
void ApplyMinigameCameraPreset(void*, const CameraPreset*);
void PlaySoundEffect(void*, s32, s32);
void StopAllSoundEffects(void*);
void SetMusicAndEffectsVolume(void*, s32, s32);
void SetActorPosition(void*, const Vec*);
#endif

static inline void FacePlayer(DrinkParticipant* host, const Vec& origin) {
    Vec direction;
    direction.x = drinkPlayerPosition.x - origin.x;
    direction.y = drinkPlayerPosition.y - origin.y;
    direction.z = drinkPlayerPosition.z - origin.z;
    CopyVector(&host->direction, &direction);
}

static inline void EnterDrinkState(SceneDrink* self, s32 state) {
    self->state = state;
    (self->*sceneDrinkTable[self->state].enter)();
}

s32 UpdateDrinkResults(SceneDrink* self, StateEvent*) {
#ifdef AWL_HOST
    switch (self->step) {
    case 0:
        if (!self->actors[0]->state && !self->actors[1]->state && IsMinigameDialogueIdle()) {
            SetDrinkPlayerExpression(self->actors[0], 0);
            SetDrinkPlayerExpression(self->actors[1], 0);
            TryOpenMinigameDialogue(0x10, 0x18);
            ++self->step;
        }
        break;
    case 1:
        if (IsMinigameDialogueIdle()) {
            self->host->target = drinkHostTarget;
            EnterDrinkGuideState(self->host, 1);
            self->camera->camera = drinkCameraSide;
            PlaySoundEffect(gSoundManager, 0x125, NULL);
            ++self->step;
        }
        break;
    case 2:
        if (!self->host->state) {
            StopAllSoundEffects(gSoundManager->voices);
            FacePlayer(self->host, self->host->position);
            bool playerWon = self->scores[0].won || self->scores[0].total > self->scores[1].total;
            self->scores[playerWon ? 0 : 1].won = 1;
            SetMinigameDialogueName(0, playerWon ? 0 : self->opponent);
            TryOpenMinigameDialogue(0x11, 0x18);
            ++self->step;
        }
        break;
    case 3:
        if (IsMinigameDialogueIdle()) {
            TryOpenMinigameDialogue(0x12, 0x18);
            ++self->step;
        }
        break;
    case 4:
        if (IsMinigameDialogueIdle()) EnterDrinkState(self, self->scores[0].won ? 6 : 7);
        break;
    }
#else
    switch (Field<s32>(self, 0x1C)) {
    case 0:
        if (Field<DrinkParticipant*>(self, 0x24)->state == 0 &&
            Field<DrinkParticipant*>(self, 0x28)->state == 0 && IsMinigameDialogueIdle()) {
            SetDrinkPlayerExpression(Field<DrinkParticipant*>(self, 0x24), 0);
            SetDrinkPlayerExpression(Field<DrinkParticipant*>(self, 0x28), 0);
            TryOpenMinigameDialogue(0x10, 0x18);
            ++Field<s32>(self, 0x1C);
        }
        break;
    case 1:
        if (IsMinigameDialogueIdle()) {
            DrinkParticipant* host = Field<DrinkParticipant*>(self, 0x2C);
            CopyVector(&Field<Vec>(host, 0x20C), &lbl_1_rodata_174);
            EnterDrinkGuideState(host, 1);
            ApplyMinigameCameraPreset(Field<void*>(self, 0x44), &lbl_1_data_B54);
            PlaySoundEffect(gSoundManager, 0x125, 0);
            ++Field<s32>(self, 0x1C);
        }
        break;
    case 2:
        if (Field<DrinkParticipant*>(self, 0x2C)->state == 0) {
            StopAllSoundEffects(Field<void*>(gSoundManager, 0x54));
            DrinkParticipant* host = Field<DrinkParticipant*>(self, 0x2C);
            FacePlayer(host, host->position);
            if (Field<u32>(self, 0x58) == 1 || Field<u32>(self, 0x4C) > Field<u32>(self, 0x70)) {
                Field<u32>(self, 0x58) = 1;
                SetMinigameDialogueName(0, 0);
            } else {
                Field<u32>(self, 0x7C) = 1;
                SetMinigameDialogueName(0, Field<s32>(self, 0x20));
            }
            TryOpenMinigameDialogue(0x11, 0x18);
            ++Field<s32>(self, 0x1C);
        }
        break;
    case 3:
        if (IsMinigameDialogueIdle()) {
            TryOpenMinigameDialogue(0x12, 0x18);
            ++Field<s32>(self, 0x1C);
        }
        break;
    case 4:
        if (IsMinigameDialogueIdle()) {
            if (Field<u32>(self, 0x58) == 1) {
                EnterDrinkState(self, 6);
            } else if (Field<u32>(self, 0x7C) == 1) {
                EnterDrinkState(self, 7);
            }
        }
        break;
    }
#endif
    return 0;
}

void StartDrinkSceneFadeIn(SceneDrink* self) {
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 2.0f, false, false);
#ifdef AWL_HOST
    SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0x7F, 2000);
    for (u32 i = 0; i < 2; ++i) {
        EnterDrinkPlayerState(self->actors[i], 0);
        SetDrinkPlayerExpression(self->actors[i], 0);
    }
    self->host->SetPosition(drinkHostPosition);
    FacePlayer(self->host, drinkHostPosition);
    EnterDrinkGuideState(self->host, 0);
    self->camera->camera = drinkCamera;
#else
    SetMusicAndEffectsVolume(Field<void*>(gSoundManager, 0x4C), 0x7F, 2000);
    EnterDrinkPlayerState(Field<DrinkParticipant*>(self, 0x24), 0);
    EnterDrinkPlayerState(Field<DrinkParticipant*>(self, 0x28), 0);
    SetDrinkPlayerExpression(Field<DrinkParticipant*>(self, 0x24), 0);
    SetDrinkPlayerExpression(Field<DrinkParticipant*>(self, 0x28), 0);
    SetActorPosition(Field<DrinkParticipant*>(self, 0x2C)->transform, &drinkHostPosition);
    FacePlayer(Field<DrinkParticipant*>(self, 0x2C), drinkHostPosition);
    EnterDrinkGuideState(Field<DrinkParticipant*>(self, 0x2C), 0);
    ApplyMinigameCameraPreset(Field<void*>(self, 0x44), &lbl_1_data_B10);
#endif
}
}

// Dolphin stores the bus clock frequency in low memory.
#ifndef AWL_HOST
static const volatile u32* const busClock = reinterpret_cast<const volatile u32*>(0x800000F8);
#endif

extern "C" {
s64 OSGetTime();
void FadeMapSoundVolume(void*, f32, f32);
extern void* gMapSoundListener;
extern SceneController* gSceneController;

#ifdef AWL_HOST
bool IsEventMasterVolumeFading(const void*);
static inline bool Fading() { return IsEventMasterVolumeFading(gSoundManager); }
#else
static inline bool Fading() {
    bool fading = true;
    void* audio = Field<void*>(gSoundManager, 0x4C);
    if (OSGetTime() / ((*busClock / 4) / 1000) - Field<s64>(audio, 0x3C8) >
            Field<u16>(audio, 0x3D0) &&
        OSGetTime() / ((*busClock / 4) / 1000) - Field<s64>(audio, 0x3D8) >
            Field<u16>(audio, 0x3E0)) {
        fading = false;
    }
    return fading;
}
#endif

s32 PollDrinkSceneFadeIn(SceneDrink* self, StateEvent*) {
    if (!gScreenEffects->fade.IsFading() && !Fading()) {
        self->state = 0;
        (self->*sceneDrinkTable[self->state].enter)();
    }
    return 0;
}

s32 FinishDrinkSceneExit(SceneDrink*, StateEvent*) {
    if (!gScreenEffects->fade.IsFading() && !Fading()) {
        FadeMapSoundVolume(gMapSoundListener, 1.0f, 0.0f);
        gSceneController->Return();
    }
    return 0;
}
}
