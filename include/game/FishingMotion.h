#ifndef GAME_FISHING_MOTION_H
#define GAME_FISHING_MOTION_H

#include "game/CameraPreset.h"
#include "game/Motion.h"
#include "game/Virtual.h"

struct ActorModel;
struct GplInstance;
struct MotionBank;
struct Playback;

inline s32 MotionStep::PlayMode() const {
    return (motion >> 10) & 3;
}

struct MotionBlend {
    u32 elapsed, duration;
    Playback* player;
    Playback* previous;
    Playback* older;
    f32 weight;
    u32 depth;
    u8 reserved[0x3C - 0x1C];
    virtual ~MotionBlend();
};

struct MotionSequence {
    const MotionStep* current;
    const MotionStep* first;
    f32 speed;
    u32 defaultTime, endTime;
    u32 defaultRepeats, repeats, completed;
    bool finished;
    bool flag21;
    u32 until;
    u32 cycles;
    u32 cycle;
    ActorModel* model;
    MotionBank* banks;
    void* expression;
    void* effect;
    MotionBlend primary, secondary;
    ActorModel* child;
    GplInstance* object;
    ActorModel* attachment;
    void* storage;

    void SetChild(GplInstance* object, ActorModel* attachment);

    void SetSequence(const MotionStep* sequence) {
        current = sequence;
        first = sequence;
        finished = false;
        flag21 = false;
        cycle = 0;
    }
};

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
    Vec min;
    Vec max;
};

struct FishingViewMotion {
    s32 mode;
    Vec target;
    Vec rotation;
    Vec offset;
    Vec direction;
};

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
