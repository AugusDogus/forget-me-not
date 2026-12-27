#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/states/FarmWorkStates.h"

#ifdef AWL_HOST
#include "game/FishingManager.h"
#include "game/SaveGame.h"

typedef FishingTask FishingBobber;
#else
struct BobberMotion;
extern "C" s32 CalculateActorPathHeading(BobberMotion*, Vec);

struct BobberMotion {
    s32 room;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec targetDirection;
    u8 field38[0xC];
    s32 heading;
    s32 castDirection;
    u8 field4C[8];
    bool onWater;

    void SetPosition(Vec point) {
        position = point;
    }

    Vec Position() const {
        return position;
    }

    void SetTarget(Vec point) {
        target = point;
    }

    void SetDirection(Vec value) {
        direction = value;
        heading = CalculateActorPathHeading(this, value);
    }

    void SetTargetDirection(Vec value) {
        targetDirection = value;
        castDirection = CalculateActorPathHeading(this, value);
    }
};

struct CastTrajectory {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool landed;
    s32 field2C;
    s32 field30;
};

struct FishingBobber : FarmWorkStates {
    s32 previousState;
    BobberMotion motion;
    CastTrajectory cast;
    s32 phase;
    s32 wait;
    u8 field318[8];
    f32 range;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
extern void* gFishingManager;
#endif
extern void* gEffectManager;
f64 sin(f64);
f32 GetCharacterModelHeight(s32);
void InitFishingArc(CastTrajectory*, const Vec*, s32);
#ifdef AWL_HOST
void SetFishingArcVelocity(CastTrajectory*, s32, f32, f32);
#else
void SetFishingArcVelocity(CastTrajectory*, f32, s32, f32, f32);
#endif
void StepFishingCast(CastTrajectory*);
void CreateWorldEffect(void*, s32, Vec*, Vec*, const Vec*, const Vec*, f32);
bool IsWithinActorPathHorizontalRadius(BobberMotion*, Vec, Vec, f32);
void PrepareFishingCastPath(FishingBobber*);
void PlayBobberSplashSound(FishingBobber*);
f32 GetFishingCastDistance();

void ChangeFishingBobberState(FishingBobber* self, s32 next) {
    if (next != 11) {
        self->previousState = self->state;
        self->state = next;
        if (self->previousState != self->state)
            (self->*farmWorkStatesTable[self->state].enter)();
    }
}

void PositionFishingBobberAtPlayer(FishingBobber* self) {
#ifdef AWL_HOST
    Vec point = gSaveGame->positions[0];
#else
    Vec point = Field<Vec>(gSaveGame, 0x29C78);
#endif
    f32 height = GetCharacterModelHeight(0) / 2.0f;
    point.y += height;
    self->motion.SetPosition(point);
    self->motion.room = 1;
}

void PrepareFishingCastPath(FishingBobber* self) {
#ifdef AWL_HOST
    Vec start = gSaveGame->positions[0];
#else
    Vec start = Field<Vec>(gSaveGame, 0x29C78);
#endif
#ifdef AWL_HOST
    Vec target = gFishingManager->cast.position;
#else
    Vec target = Field<Vec>(gFishingManager, 0x54);
#endif
    self->motion.SetTarget(target);
    self->motion.targetRoom = self->motion.room;
    self->range = PSVECDistance(&start, &target);

    Vec direction;
    Vec horizontal = target;
    horizontal.y = start.y;
    PSVECSubtract(&horizontal, &start, &direction);
    Vec away, offset;
    PSVECSubtract(&start, &horizontal, &away);
    if (away.x != 0.0f || away.y != 0.0f || away.z != 0.0f)
        PSVECNormalize(&away, &away);
    PSVECScale(&away, &offset, self->range / 5.0);
    PSVECAdd(&offset, &start, &start);

    self->motion.SetPosition(start);
#ifdef AWL_HOST
    self->motion.SetTarget(gFishingManager->cast.position);
#else
    self->motion.SetTarget(Field<Vec>(gFishingManager, 0x54));
#endif
    self->motion.SetDirection(direction);
    self->motion.SetTargetDirection(direction);
}

void PrepareFishingReturnPath(FishingBobber* self) {
    Vec start = self->motion.Position();
#ifdef AWL_HOST
    Vec target = gSaveGame->positions[0];
#else
    Vec target = Field<Vec>(gSaveGame, 0x29C78);
#endif
    target.y += 0.8;
    self->motion.SetTarget(target);
    self->motion.targetRoom = self->motion.room;
    self->range = PSVECDistance(&start, &target);

    Vec direction;
    Vec horizontal = target;
    horizontal.y = start.y;
    PSVECSubtract(&horizontal, &start, &direction);
    self->motion.SetPosition(start);
    self->motion.SetTarget(target);
    self->motion.SetDirection(direction);
    self->motion.SetTargetDirection(direction);
}

void BeginFishingBobberCast(FishingBobber* self) {
#ifdef AWL_HOST
    self->mode = 1;
#else
    Field<s32>(self, 0x26C) = 1;
#endif
    PrepareFishingCastPath(self);
    f32 gravity = -0.05f / self->range;
    Vec point = self->motion.Position();
    InitFishingArc(&self->cast, &point, 45);
#ifdef AWL_HOST
    SetFishingArcVelocity(&self->cast, self->motion.targetAngle, 45.0f, 1.2 * self->range);
#else
    SetFishingArcVelocity(&self->cast, 45.0f, self->motion.castDirection, 1.2 * self->range, gravity);
#endif
    Vec acceleration = {0.0f, 0.0f, 0.0f};
    acceleration.y = gravity;
    self->cast.acceleration = acceleration;
}

s32 UpdateFishingBobberCast(FishingBobber* self) {
    CastTrajectory* cast = &self->cast;
    f32 x = cast->position.x;
    f32 z = cast->position.z;
    StepFishingCast(&self->cast);
    Vec point;
#ifdef AWL_HOST
    if (!IsWithinActorPathHorizontalRadius(&self->motion, gSaveGame->positions[0], self->cast.position,
#else
    if (!IsWithinActorPathHorizontalRadius(&self->motion, Field<Vec>(gSaveGame, 0x29C78), self->cast.position,
#endif
                     self->range)) {
        point = self->cast.position;
        point.x = x;
        point.z = z;
    } else {
        point = self->cast.position;
    }
    self->motion.SetPosition(point);
    return 0;
}

static inline void Splash(FishingBobber* self) {
    CreateWorldEffect(gEffectManager, 0x18, &self->motion.position, &self->motion.direction, NULL, NULL,
                0.0f);
    PlayBobberSplashSound(self);
}

s32 CheckFishingBobberLanding(FishingBobber* self) {
    if (!self->cast.landed)
        return 0;
    self->motion.onWater = true;
#ifdef AWL_HOST
    self->motion.SetPosition(gFishingManager->cast.position);
#else
    self->motion.SetPosition(Field<Vec>(gFishingManager, 0x54));
#endif
    Splash(self);
    ChangeFishingBobberState(self, 2);
    return 0;
}

s32 UpdateFishingBobberSettling(FishingBobber* self) {
    self->phase -= 20;
    f32 drop = (self->phase / 360) * sin(0.017453292f * (self->phase % 360)) / 60.0;
    Vec point = self->motion.Position();
    point.y -= drop;
    self->motion.SetPosition(point);
    return 0;
}

s32 UpdateFishingBobberDrift(FishingBobber* self) {
    self->phase += 10;
    self->phase %= 360;
    f32 angle = self->phase;
    angle = 0.017453292f * angle;
    f32 drop = sin(angle) / 180.0;
    Vec point = self->motion.Position();
    point.y -= drop;
    Vec clamped;
    gMapWorld->ClampFishingPoint(&clamped, &point);
    point = clamped;
#ifdef AWL_HOST
    if (IsWithinActorPathHorizontalRadius(&self->motion, gSaveGame->positions[0], point,
#else
    if (IsWithinActorPathHorizontalRadius(&self->motion, Field<Vec>(gSaveGame, 0x29C78), point,
#endif
                    1.0f + GetFishingCastDistance()) == true) {
#ifdef AWL_HOST
        s32 area = gFishingManager->cast.area;
#else
        s32 area = Field<s32>(gFishingManager, 0x68);
#endif
        if (area == 0 || area == 1)
            point.x -= 1.0f / 150.0f;
    }
    self->motion.SetPosition(point);
    return 0;
}

s32 UpdateBobberNibble(FishingBobber* self) {
    self->phase += 10;
    f32 angle = (self->phase * 4) % 360;
    angle = 0.017453292f * angle;
    f32 drop = sin(angle) / 80.0;
    Vec point = self->motion.Position();
    point.y -= drop;
    self->motion.SetPosition(point);
    return 0;
}

void BeginBobberBite(FishingBobber* self) {
    self->phase = 0;
#ifdef AWL_HOST
    self->mode = 1;
#else
    Field<s32>(self, 0x26C) = 1;
#endif
    Splash(self);
}

s32 UpdateBobberBite(FishingBobber* self) {
    self->phase += 18;
    f32 drop = sin(0.017453292f * (self->phase % 360)) / 10.0;
    f32 ripple = sin(0.017453292f * ((self->phase * 4) % 360)) / 20.0;
    Vec point;
    if (self->phase < 90) {
        point = self->motion.Position();
        point.y -= drop;
    } else if (self->phase < 270) {
        point = self->motion.Position();
    } else {
        point = self->motion.Position();
        point.y -= drop;
    }
    point.y += ripple;
    self->motion.SetPosition(point);
    return 0;
}
}
