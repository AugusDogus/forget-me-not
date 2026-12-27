#include "dolphin/mtx.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/State.h"

struct FishArc {
    Vec position;
    Vec velocity;
    Vec acceleration;
    u8 data[0x10];
};

struct FishBehavior {
    u8 data[0x26C];
    s32 action;
    u8 data270[0x14];
    u32 pose;
    Vec position;
    Vec direction;
    u8 data2A0[4];
    Vec target;
    u8 data2B0[0x18];
    s32 angle;
    s32 arcAngle;
    u8 data2D0[8];
    bool active;
    FishArc arc;
    s32 timer;
    s32 interval;
    u8 turn;
    f32 verticalStep;
    f32 distance;

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }

    Vec Target() const {
        return target;
    }

    void SetPosition(Vec value) {
        position = value;
    }
};

extern "C" {
extern void* gEffectManager;
extern s32 lbl_80348934;
extern s32 lbl_80348938;
extern s32 lbl_8034893C;
extern s32 lbl_80348940;
extern s32 lbl_80348944;
extern s32 lbl_80348948;
extern s32 lbl_8034894C;
void SetActorPathHeading(void*, s32);
void CreateWorldEffect(void*, s32, Vec*, const Vec*, const Vec*, s32, f32);
void PrepareFishingReturnPath(FishBehavior*);
void PlayFishSplashSound(FishBehavior*);
void InitFishingArc(FishArc*, Vec, s32);
void SetFishingArcVelocity(FishArc*, f32, s32, f32, f32);
void StepTimedFishingArc(FishArc*);

static inline s32 InRange(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

s32 UpdateHookedFishMotion(FishBehavior* fish, StateEvent*) {
    s32 angle = fish->angle;
    if (fish->turn == 0) {
        angle += InRange(lbl_80348934, lbl_80348938) + 10;
    } else if (fish->turn == 1) {
        angle -= InRange(lbl_8034893C, lbl_80348940) + 10;
    }
    SetActorPathHeading(&fish->pose, angle);

    Vec position;
    Vec step = fish->Direction();
    Vec start = fish->Position();
    PSVECScale(&step, &step, 0.06f);
    PSVECAdd(&step, &start, &step);
    fish->SetPosition(step);
    position = fish->Position();
    gMapWorld->ClampFishingPoint(&position, &position);
    fish->SetPosition(position);

    fish->timer++;
    if (fish->timer > fish->interval) {
        fish->timer = 0;
        fish->interval = InRange(lbl_80348944, lbl_80348948) + 10;
        fish->turn = NextRandom() % (lbl_8034894C + 1) != 0;
        CreateWorldEffect(gEffectManager, 24, &fish->position, &fish->direction, 0, 0, 0.0f);
        PlayFishSplashSound(fish);
    }
    return 0;
}
}

template <s32 action> static inline void BeginFishArc(FishBehavior* fish) {
    fish->active = false;
    fish->action = action;
    PrepareFishingReturnPath(fish);
    f32 gravity = -0.05f / fish->distance;
    InitFishingArc(&fish->arc, fish->Position(), 45);
    SetFishingArcVelocity(&fish->arc, 45.0f, fish->arcAngle, 1.2 * fish->distance, gravity);
    Vec acceleration = {0.0f, 0.0f, 0.0f};
    acceleration.y = gravity;
    fish->arc.acceleration = acceleration;
    fish->verticalStep = (fish->Target().y - fish->Position().y) / 45.0f;
}

static inline void UpdateFishArc(FishBehavior* fish, Vec* position) {
    StepTimedFishingArc(&fish->arc);
    fish->arc.position.y += fish->verticalStep;
    *position = fish->arc.position;
}

extern "C" {
void BeginCaughtFishReturn(FishBehavior* fish) {
    BeginFishArc<2>(fish);
}

s32 UpdateCaughtFishReturn(FishBehavior* fish, StateEvent*) {
    Vec position;
    UpdateFishArc(fish, &position);
    fish->SetPosition(position);
    return 0;
}

void BeginMissedFishBobberReturn(FishBehavior* fish) {
    BeginFishArc<1>(fish);
}

s32 UpdateMissedFishBobberReturn(FishBehavior* fish, StateEvent*) {
    Vec position;
    UpdateFishArc(fish, &position);
    fish->SetPosition(position);
    return 0;
}
}
