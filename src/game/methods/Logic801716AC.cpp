#include "dolphin/mtx.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/FishingTask.h"

typedef CastTrajectory FishArc;
typedef FishingTask FishBehavior;
#else
struct FishArc {
    Vec position;
    Vec velocity;
    Vec acceleration;
    u8 data[0x10];
};

struct FishBehavior {
    u8 data[0x26C];
    s32 mode;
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
    FishArc cast;
    s32 phase;
    s32 wait;
    u8 turn;
    f32 verticalStep;
    f32 range;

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
#endif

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
void CreateWorldEffect(void*, s32, Vec*, const Vec*, const Vec*, Vec*, f32);
void PrepareFishingReturnPath(FishBehavior*);
void PlayFishSplashSound(FishBehavior*);
#ifdef AWL_HOST
void InitFishingArc(FishArc*, const Vec*, s32);
void SetFishingArcVelocity(FishArc*, s32, f32, f32);
#else
void InitFishingArc(FishArc*, Vec, s32);
void SetFishingArcVelocity(FishArc*, f32, s32, f32, f32);
#endif
void StepTimedFishingArc(FishArc*);

static inline s32 InRange(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

s32 UpdateHookedFishMotion(FishBehavior* fish, StateEvent*) {
#ifdef AWL_HOST
    s32 angle = fish->motion.angle;
#else
    s32 angle = fish->angle;
#endif
    if (fish->turn == 0) {
        angle += InRange(lbl_80348934, lbl_80348938) + 10;
    } else if (fish->turn == 1) {
        angle -= InRange(lbl_8034893C, lbl_80348940) + 10;
    }
#ifdef AWL_HOST
    SetActorPathHeading(&fish->motion, angle);
#else
    SetActorPathHeading(&fish->pose, angle);
#endif

    Vec position;
#ifdef AWL_HOST
    Vec step = fish->motion.Direction();
#else
    Vec step = fish->Direction();
#endif
    Vec start = fish->Position();
    PSVECScale(&step, &step, 0.06f);
    PSVECAdd(&step, &start, &step);
#ifdef AWL_HOST
    fish->motion.SetPosition(step);
#else
    fish->SetPosition(step);
#endif
    position = fish->Position();
    gMapWorld->ClampFishingPoint(&position, &position);
#ifdef AWL_HOST
    fish->motion.SetPosition(position);
#else
    fish->SetPosition(position);
#endif

    fish->phase++;
    if (fish->phase > fish->wait) {
        fish->phase = 0;
        fish->wait = InRange(lbl_80348944, lbl_80348948) + 10;
        fish->turn = NextRandom() % (lbl_8034894C + 1) != 0;
#ifdef AWL_HOST
        CreateWorldEffect(gEffectManager, 24, &fish->motion.position, &fish->motion.direction, 0, 0, 0.0f);
#else
        CreateWorldEffect(gEffectManager, 24, &fish->position, &fish->direction, 0, 0, 0.0f);
#endif
        PlayFishSplashSound(fish);
    }
    return 0;
}
}

template <s32 action> static inline void BeginFishArc(FishBehavior* fish) {
#ifdef AWL_HOST
    fish->motion.onWater = false;
#else
    fish->active = false;
#endif
    fish->mode = action;
    PrepareFishingReturnPath(fish);
    f32 gravity = -0.05f / fish->range;
#ifdef AWL_HOST
    InitFishingArc(&fish->cast, &fish->motion.position, 45);
    SetFishingArcVelocity(&fish->cast, fish->motion.targetAngle, 45.0f, 1.2 * fish->range);
#else
    InitFishingArc(&fish->cast, fish->Position(), 45);
    SetFishingArcVelocity(&fish->cast, 45.0f, fish->arcAngle, 1.2 * fish->range, gravity);
#endif
    Vec acceleration = {0.0f, 0.0f, 0.0f};
    acceleration.y = gravity;
    fish->cast.acceleration = acceleration;
#ifdef AWL_HOST
    fish->verticalStep = (fish->motion.target.y - fish->Position().y) / 45.0f;
#else
    fish->verticalStep = (fish->Target().y - fish->Position().y) / 45.0f;
#endif
}

static inline void UpdateFishArc(FishBehavior* fish, Vec* position) {
    StepTimedFishingArc(&fish->cast);
    fish->cast.position.y += fish->verticalStep;
    *position = fish->cast.position;
}

extern "C" {
void BeginCaughtFishReturn(FishBehavior* fish) {
    BeginFishArc<2>(fish);
}

s32 UpdateCaughtFishReturn(FishBehavior* fish, StateEvent*) {
    Vec position;
    UpdateFishArc(fish, &position);
#ifdef AWL_HOST
    fish->motion.SetPosition(position);
#else
    fish->SetPosition(position);
#endif
    return 0;
}

void BeginMissedFishBobberReturn(FishBehavior* fish) {
    BeginFishArc<1>(fish);
}

s32 UpdateMissedFishBobberReturn(FishBehavior* fish, StateEvent*) {
    Vec position;
    UpdateFishArc(fish, &position);
#ifdef AWL_HOST
    fish->motion.SetPosition(position);
#else
    fish->SetPosition(position);
#endif
    return 0;
}
}
