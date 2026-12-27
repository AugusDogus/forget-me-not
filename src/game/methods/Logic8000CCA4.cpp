#include "dolphin/vi.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/ScreenFade.h"
#include "hsd/Controller.h"

struct DiscStream;

enum ResetPhase { PollButton, WaitForRelease, FinishReset };

enum { OS_RESET_RESTART = 0, OS_RESET_HOTRESET = 1 };

ResetPhase resetPhase;
bool resetBlocked;
bool resetToMenu;
ScreenFade* resetFade;

extern Task* gSoundManager;
extern u8 padStatus[4][0x44];

char resetSource[] = "Reset.cpp";

extern "C" {
BOOL OSGetResetButtonState();
void OSResetSystem(int reset, u32 code, BOOL forceMenu);
void GXAbortFrame();
void HSD_PadReset();
void* memset(void*, int, size_t);

s32 CancelScreenFade(void*);
void BeginScreenFade(void*, void*, void*, s8, u8, f32);
#ifdef AWL_HOST
void* AwlGetSoundStudio(void*);
DiscStream* GetEventDiscStream(void*);
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
#endif
void SetDiscStreamVolume(DiscStream*, u8, u16);
void StopAllRumble();
}

static inline void BeginResetFade(ScreenFade* fade, GXColor from, GXColor& to) {
    BeginScreenFade(fade, &from, &to, true, true, 1.0f);
}

extern "C" {

void PollResetButton(bool) {
    if (OSGetResetButtonState()) {
        resetFade = new (resetSource, 49) ScreenFade;
        resetPhase = WaitForRelease;
    }
}

void StartResetAfterRelease(bool enabled) {
    if (resetBlocked) {
        return;
    }
    // A menu request can proceed even while the hardware button is down.
    if (!OSGetResetButtonState() || resetToMenu) {
        if (enabled) {
            CancelScreenFade(resetFade);
            GXColor black = {0, 0, 0, 255};
            BeginResetFade(resetFade, resetFade->target, black);
            gTasks->Register(resetFade, 0x10000);
#ifdef AWL_HOST
            SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 0, 800);
            SetDiscStreamVolume(GetEventDiscStream(gSoundManager), 0, 800);
#else
            SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 800);
            SetDiscStreamVolume(&Field<DiscStream>(gSoundManager, 0x80), 0, 800);
#endif
        }
        StopAllRumble();
        resetPhase = FinishReset;
    }
}

void FinishSystemReset(bool enabled) {
    if (resetBlocked) {
        return;
    }
    gClock->running = false;
    memset(padStatus, 0, sizeof(padStatus));
    if (enabled && resetFade->phase == ScreenFade::Fading) {
        return;
    }

    delete resetFade;
    delete gSoundManager;
    // Wait for the blanking request to take effect before resetting the controllers.
    GXAbortFrame();
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
    HSD_PadReset();
    if (resetToMenu) {
        OSResetSystem(OS_RESET_HOTRESET, 0, TRUE);
    } else {
        OSResetSystem(OS_RESET_RESTART, 0, FALSE);
    }
}
}

void (*resetHandlers[])(bool) = {PollResetButton, StartResetAfterRelease, FinishSystemReset};

void InitializeReset() {
    resetPhase = PollButton;
    resetBlocked = false;
    resetToMenu = false;
}

void DispatchReset(bool enabled) {
    resetHandlers[resetPhase](enabled);
}

extern "C" void RequestResetToMenu() {
    switch (resetPhase) {
    case PollButton:
        resetToMenu = true;
        resetFade = new (resetSource, 130) ScreenFade;
        resetPhase = WaitForRelease;
        break;
    }
}

extern "C" bool IsSystemResetReady() {
    return resetPhase >= FinishReset && !resetBlocked;
}
