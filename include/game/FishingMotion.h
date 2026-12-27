#ifndef GAME_FISHING_MOTION_H
#define GAME_FISHING_MOTION_H

#include "game/CameraPreset.h"
#include "game/Virtual.h"

#include "game/MotionSequence.h"

#ifdef AWL_HOST
struct FishingTask;
#else
// The bobber and the hooked fish use the same actor.
struct FishingTask : Polymorphic<0x10> {
    u8 data14[0x26C - 0x14];
    s32 mode;
    u8 data270[0x288 - 0x270];
    Vec position;
    u8 data294[0x2D8 - 0x294];
    bool onWater;
    u8 data2D9[0x310 - 0x2D9];
    s32 phase;

    Vec Position() const {
        return position;
    }
};

struct OrbitCamera {
    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Vec position;
    Vec orbitRotation;
    bool enabled;
    bool limited;
    Vec minimum;
    Vec maximum;
};

struct FishingViewMotion {
    s32 mode;
    Vec target;
    Vec rotation;
    Vec offset;
    Vec direction;
};
#endif

struct FishingManager;
struct FishingView;

struct FishingCatch {
    enum State { Idle, Casting, Waiting, Reeling, Done };

    Vec position;
    s32 fishIndex;
    s32 species;
    s32 area;
    s32 rod;
    s16 nibbles;
    s16 wait;
    s16 nibbleTimer;
    s16 biteTimer;
    s16 reelTimer;
};

extern "C" {
MotionSequence* ResetMotionSequence(MotionSequence*);
bool SelectMotionSequence(MotionSequence*, const MotionStep*);
void StartMotionStep(MotionSequence*);
void UpdateMotionAttachments(MotionSequence*);
void SetMotionChildObject(MotionSequence*, GplInstance*);

void PlayFishSplashSound();
void ChangeFishingBobberState(FishingTask*, s32 state);
void CreateFishingActor(FishingManager*);
void DeleteFishingActor(FishingManager*);
void PrepareFishingCast(FishingManager*);
void SetFishingCastView(FishingManager*);
void CalculateFishingCastPoint(FishingManager*, Vec* result, const Vec* start, const Vec* direction);
bool ResolveFishingCast(FishingManager*);
bool BeginFishingWait(FishingManager*);
bool RejectFishingCast(FishingManager*);
void ChooseFishForArea(FishingManager*);
s32 RollFishSpecies(FishingManager*, s32 area);
s32 RollFishSize(FishingManager*, s32 species);
bool TryHookFish(FishingManager*);
void BeginReelingFish(FishingManager*);
s32 GetFishReelFrames(FishingManager*, s32 fishIndex);
}

#endif
