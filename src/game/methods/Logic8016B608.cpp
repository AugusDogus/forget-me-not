#include "game/ActorSpeed.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"
#include "game/states/SimpleMotionStates.h"

typedef SimpleMotionStates Owner;

StateEntry<SimpleMotionStates, 5, s32 (SimpleMotionStates::*)(s32)> simpleMotionStatesTable[] = {
    {&Owner::fn_80168A20, {&Owner::ChooseDogWanderSpeed, &Owner::fn_80168ABC, &Owner::fn_80168AC4, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion0, {&Owner::fn_80168B50, &Owner::CheckDogMotion0Timeout, &Owner::fn_80168BA8, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion2, {&Owner::fn_80168C34, &Owner::CheckDogMotion2Timeout, &Owner::fn_80168C8C, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion4, {&Owner::fn_80168D18, &Owner::CheckDogMotion4Timeout, &Owner::fn_80168D70, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion5, {&Owner::fn_80168DFC, &Owner::CheckDogMotion5Timeout, &Owner::fn_80168E54, &Owner::HandleDogMotionEvent}},
    {&Owner::BeginDogFoodApproach, {&Owner::AdvanceDogFoodApproach, &Owner::CheckDogFoodAvailability, &Owner::fn_801691F0, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion6, {&Owner::fn_80169410, &Owner::CheckDogMotion6Timeout, &Owner::fn_80169468, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion9, {&Owner::fn_801694F4, &Owner::CheckDogMotion9Timeout, &Owner::fn_8016954C, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion10, {&Owner::fn_801695D8, &Owner::CheckDogMotion10Timeout, &Owner::fn_80169630, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion14, {&Owner::fn_80169A8C, &Owner::FinishDogMotion14, &Owner::fn_80169AE4, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion16, {&Owner::fn_80169B70, &Owner::FinishDogMotion16, &Owner::fn_80169BC8, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion17, {&Owner::fn_80169C54, &Owner::FinishDogMotion17, &Owner::fn_80169CAC, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion19, {&Owner::fn_80169D38, &Owner::FinishDogMotion19, &Owner::fn_80169D90, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion20, {&Owner::fn_80169E1C, &Owner::FinishDogMotion20, &Owner::fn_80169E74, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion1, {&Owner::AdvanceDogWanderMotion1, &Owner::CheckDogWanderMotion1End, &Owner::fn_80169770, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion7, {&Owner::AdvanceDogWanderMotion7, &Owner::CheckDogWanderMotion7End, &Owner::fn_801698B8, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion8, {&Owner::AdvanceDogWanderMotion8, &Owner::CheckDogWanderMotion8End, &Owner::fn_80169A00, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion11, {&Owner::fn_80169F18, &Owner::CheckDogCarryLimit, &Owner::fn_80169F68, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion12, {&Owner::fn_8016A00C, &Owner::fn_8016A014, &Owner::fn_8016A01C, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion2Alt, {&Owner::fn_8016A0A8, &Owner::CheckDogMotion2AltTimeout, &Owner::fn_8016A100, &Owner::HandleDogMotionEvent}},
    {&Owner::BeginDogRetreat, {&Owner::AdvanceDogRetreat, &Owner::CheckDogRetreatEnd, &Owner::fn_8016A3E4, &Owner::HandleDogMotionEvent}},
    {&Owner::BeginDogSoundSequence, {&Owner::fn_8016A4B4, &Owner::ContinueDogSoundSequence, &Owner::fn_8016A57C, &Owner::HandleDogMotionEvent}},
    {&Owner::BeginDogReactionRun, {&Owner::AdvanceDogReactionRun, &Owner::CheckDogReactionRunEnd, &Owner::fn_8016A800, &Owner::HandleDogMotionEvent}},
    {&Owner::BeginDogFacingReaction, {&Owner::fn_8016A95C, &Owner::FinishDogFacingReaction, &Owner::fn_8016A9B4, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion18, {&Owner::fn_8016AA40, &Owner::TickDogMotion18, &Owner::fn_8016AA98, &Owner::HandleDogMotionEvent}},
    {&Owner::StartMotion19Alt, {&Owner::fn_8016AB24, &Owner::TickDogMotion19Alt, &Owner::fn_8016AB7C, &Owner::HandleDogMotionEvent}},
    {&Owner::StartDogTargetTracking, {&Owner::UpdateDogTargetTracking, &Owner::fn_8016C4D8, &Owner::fn_8016C4E0, &Owner::HandleDogMotionEvent}},
    {&Owner::PrepareDogPickup, {&Owner::fn_8016ABE4, &Owner::fn_8016ABEC, &Owner::fn_8016ABF4, &Owner::AdvanceDogPickupOrPlacement}},
    {&Owner::StartDogPickupMotion, {&Owner::fn_8016ACB0, &Owner::BeginCarriedDogState, &Owner::fn_8016ACE8, &Owner::HandleDogMotionEvent}},
    {&Owner::ResumeMotion11, {&Owner::fn_8016AD74, &Owner::TickMotion2, &Owner::fn_8016AE00, &Owner::AdvanceDogPickupOrPlacement}},
    {&Owner::PlaceDogAtRequestedPosition, {&Owner::fn_8016AF18, &Owner::FinishDogPlacement, &Owner::fn_8016AF88, &Owner::IgnoreDogMotionEvent}},
    {&Owner::FaceDogTowardPlayer, {&Owner::fn_8016B078, &Owner::fn_8016B080, &Owner::fn_8016B088, &Owner::AdvanceDogReactionOrJump}},
    {&Owner::ResumeMotion17, {&Owner::fn_8016B114, &Owner::fn_8016B11C, &Owner::FinishDogReactionAndNotify, &Owner::IgnoreDogMotionEvent}},
    {&Owner::StartMotion3, {&Owner::fn_80169290, &Owner::FinishDogFeeding, &Owner::fn_80169384, &Owner::HandleDogMotionEvent}},
    {&Owner::StartDogRunToRestArea, {&Owner::AdvanceDogRunToRestArea, &Owner::FinishDogRunToRestArea, &Owner::fn_8016B3EC, &Owner::HandleDogMotionEvent}},
    {&Owner::StartDogWalkToRestSpot, {&Owner::AdvanceDogWalkToRestSpot, &Owner::FinishDogWalkToRestSpot, &Owner::fn_8016B600, &Owner::HandleDogMotionEvent}},
    {&Owner::StartDogWalkFromRestSpot, {&Owner::AdvanceDogWalkFromRestSpot, &Owner::FinishDogWalkFromRestSpot, &Owner::fn_8016B82C, &Owner::HandleDogMotionEvent}},
    {&Owner::StartDogRest, {&Owner::fn_8016B9B4, &Owner::EndDogRestDuringActiveHours, &Owner::fn_8016BA14, &Owner::HandleDogMotionEvent}},
    {&Owner::StartDogRunToPlayer, {&Owner::AdvanceDogRunToPlayer, &Owner::FinishDogRunToPlayer, &Owner::fn_8016BC20, &Owner::HandleDogMotionEvent}},
    {&Owner::fn_8016BC28, {&Owner::fn_8016BC2C, &Owner::fn_8016BC34, &Owner::fn_8016BC3C, &Owner::AdvanceDogReactionOrJump}},
    {&Owner::StartDogJump, {&Owner::AdvanceDogJump, &Owner::FinishDogJumpOnLanding, &Owner::fn_8016BEEC, &Owner::IgnoreDogMotionEvent}},
    {&Owner::StartDogWalkAfterJump, {&Owner::AdvanceDogWalkAfterJump, &Owner::FinishDogWalkAfterJump, &Owner::fn_8016C1F0, &Owner::IgnoreDogMotionEvent}},
};

struct ActorPath {
    s32 room;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec heading;
    f32 step;
    bool active;
    u32 timer;
    s32 angle;
    s32 targetAngle;
    u32 field4C;
    s32 index;

    void SetPosition(Vec v) {
        CopyVector(&position, &v);
    }
};

union MotionVector {
    Vec vector;
    f32 component[3];
};

struct ActorMoveRequest {
    s32 room;
    MotionVector position;
    MotionVector direction;
    bool active;
};

struct ActorJumpRequest {
    MotionVector destination;
    MotionVector delta;
    f32 distance;
};

struct MotionEvent {
    s32 sender;
    s32 kind;
    void* payload;
};

struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool stopped;
    s32 frame, duration;
};

struct MovingActor : ActorMotion {
    u8 dataDC[0x20];
    ActorPath path;
    u32 field150;
    s32 state;
    u8 data158[0x17C - 0x158];
    u8 scheduled;
    u32 startOffset;
    u32 endOffset;
    u32 field188;
    s32 sender;
    ActorMoveRequest move;
    ActorJumpRequest jump;
    ItemMotion jumpMotion;
    u32 timer;

    SimpleMotion* Motion() {
        return reinterpret_cast<SimpleMotion*>(this);
    }
};

struct MotionChoice {
    s32 state, minimum, maximum;
};

struct MotionTable {
    const MotionChoice* choices;
    const u8* weights;
};

struct ActorDestination {
    s32 room;
    Vec position;
};

struct ActorNotice {
    s32 sender, kind;
    void* payload;
    s32 item, target, type, group, room;
    Vec position;
    f32 radius;

    ActorNotice(s32 sender, s32 target)
        : sender(sender), kind(0x1C), payload(NULL), item(0), target(target), type(-1), group(-1),
          room(0), position(origin), radius(0.0f) {}

    virtual ~ActorNotice() {}
};

struct WorldPositions {
    enum { PositionOffset = 0x29C78 };

    u8 data[PositionOffset];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

extern "C" {
extern u32 lbl_80348918;
extern u32 lbl_8034891C;
extern u32 lbl_80348924;
extern void* gRuntimeState;
extern WorldPositions* gSaveGame;
extern const MotionTable lbl_802565E0[];
extern const MotionTable lbl_80256654[];
extern const MotionTable lbl_80256770[];
extern const MotionTable lbl_802567D0[];
extern const MotionTable lbl_802568D0[];
extern const MotionTable lbl_80256A18[];
double cos(double);
void SetActorPosition(void*, Vec);
void SetActorLocation(void*, s32, Vec);
s32 SendActorMessage(ActorNotice*);
s32 ResidentProfileValue(ResidentSave*, s32);
void StartItemMotion(ItemMotion*, const Vec*);
void StepItemMotionToGround(ItemMotion*);
void SetActorPathHeading(ActorPath*, s32);
void SetActorPathTargetHeading(ActorPath*, s32);
void TrackActorPathTarget(ActorPath*, s32);
void SetActorPathTargetByHeading(ActorPath*, s32, s32, f32);
void SetActorPathDestination(ActorPath*, s32, Vec);
u8 AdvanceActorPath(ActorPath*, s32);
void SetActorPathCollider(ActorPath*, void*);
s32 CalculateActorPathHeading(ActorPath*, Vec);
ActorDestination* GetDogMotionSpawn(s32);
bool CanDogReachTarget(MovingActor*);
s32 ClassifyDogTargetDistance(MovingActor*, s32, f32);
void BeginTimedDogMotion(MovingActor*, s32, s32, s32);
u8 TryStartDogReaction(MovingActor*);
bool IsDogWithinActiveHours(MovingActor*);
void SelectNextDogMotion(MovingActor*);
bool SelectDogResidentAffinityMotion(MovingActor*);
bool SelectDogFallbackReaction(MovingActor*);
void SelectDogBadWeatherMotion(MovingActor*);
void SelectDogFairWeatherMotion(MovingActor*);
void SelectDogUnscheduledMotion(MovingActor*);
void RollDogMotionChoice(MovingActor*, u8, const u8*, const MotionChoice*, s32*, s32*, s32*);
}

static inline const Vec& GetPosition(s32 index) {
    index = index * sizeof(Vec) + WorldPositions::PositionOffset;
    return Field<Vec>(gSaveGame, index);
}

static inline s32 Direction(ActorPath* path, const Vec& delta) {
    return CalculateActorPathHeading(path, delta);
}

static inline void Turn(ActorPath* path, Vec v) {
    CopyVector(&path->direction, &v);
    path->angle = Direction(path, v);
}

static inline void SetHeading(ActorPath* path, Vec v) {
    CopyVector(&path->heading, &v);
    path->targetAngle = Direction(path, v);
}

static inline void Face(MovingActor* self, Vec v) {
    CopyVector(&Field<Vec>(self, 0x58), &v);
}

static inline void SendNotice(MovingActor* self) {
    s32 target = self->sender;
    ActorNotice event(Field<s32>(Field<void*>(self, 0x14), 4), target);
    SendActorMessage(&event);
}

extern "C" void StartDogWalkFromRestSpot(MovingActor* self) {
    self->path.active = true;
    self->Motion()->SetMode(0);
    self->Motion()->Play(1, ActorSpeed(self->id).Get());
    Vec delta = GetDogMotionSpawn(1)->position;
    Vec position = self->path.position;
    PSVECSubtract(&delta, &position, &delta);
    ActorPath* path = &self->path;
    path->step = ActorSpeed(self->id).Get() / 30.0f;
    Turn(path, delta);
    SetActorPathDestination(path, path->room, GetDogMotionSpawn(1)->position);
    path->active = false;
}

extern "C" void StartDogRest(MovingActor* self) {
    self->path.active = true;
    self->scheduled = true;
    self->Motion()->SetMode(4);
    self->Motion()->Play(6, ActorSpeed(self->id).Get());
    self->path.SetPosition(GetDogMotionSpawn(2)->position);
    SetActorPosition(&Field<u8>(self, 0x30), self->path.position);
    Turn(&self->path, unitZ);
    Face(self, self->path.direction);
    Field<f32>(self, 0x68) = cos(1.0);
    self->path.timer = 0;
}

extern "C" s32 EndDogRestDuringActiveHours(MovingActor* self, StateEvent*) {
    if (!IsDogWithinActiveHours(self)) {
        return 0;
    }
    Field<f32>(self, 0x68) = cos(3.14159265358979323846f);
    SelectNextDogMotion(self);
    return 0;
}

extern "C" void StartDogRunToPlayer(MovingActor* self) {
    ActorPath* path = &self->path;
    f32 speed = 2.0f * ActorSpeed(self->id).Get();
    self->Motion()->SetMode(0);
    self->Motion()->Play(7, speed);
    Vec delta = self->path.position;
    Vec target = gSaveGame->positions[0];
    PSVECSubtract(&target, &delta, &delta);
    path->step = speed / 30.0f;
    Turn(path, delta);
    SetActorPathDestination(path, path->room, target);
    path->active = false;
    self->timer = 0;
}

extern "C" void StartDogJump(MovingActor* self) {
    GplInstance* object = Field<GplInstance*>(Field<void*>(self->model, 0x14), 0x14);
    MtxPtr matrix = object->Matrix();
    Vec delta;
    Vec start;
    Vec position = {0.0f, 0.0f, 0.0f};
    position.x = matrix[0][3];
    position.y = matrix[1][3];
    position.z = matrix[2][3];
    CopyVector(&start, &position);
    PSVECSubtract(&self->jump.destination.vector, &start, &delta);
    delta.y = 0.0f;
    PSVECNormalize(&delta, &delta);
    Vec facing = delta;
    CopyVector(&self->path.direction, &facing);
    self->path.angle = Direction(&self->path, facing);
    CopyVector(&Field<Vec>(self, 0x58), &delta);
    PSVECScale(&delta, &delta, 0.055f);
    delta.y = 0.125f;
    StartItemMotion(&self->jumpMotion, &start);
    CopyVector(&self->jumpMotion.velocity, &delta);
    Vec gravity = {0.0f, -0.016f, 0.0f};
    CopyVector(&self->jumpMotion.acceleration, &gravity);
    self->Motion()->SetMode(0);
    self->Motion()->Play(1, ActorSpeed(self->id).Get());
    Field<bool>(self->model, 0x15C) = false;
    self->path.SetPosition(self->jumpMotion.position);
}

extern "C" s32 AdvanceDogJump(MovingActor* self, StateEvent*) {
    StepItemMotionToGround(&self->jumpMotion);
    self->path.SetPosition(self->jumpMotion.position);
    return 0;
}

extern "C" void StartDogWalkAfterJump(MovingActor* self) {
    self->Motion()->SetMode(0);
    self->Motion()->Play(1, ActorSpeed(self->id).Get());
    ActorPath* path = &self->path;
    path->step = ActorSpeed(self->id).Get() / 30.0f;
    Turn(path, self->jump.delta.vector);
    SetActorPathTargetByHeading(path, path->room, path->angle, self->jump.distance);
    path->active = false;
    SetActorPathCollider(path, self->fieldC4);
    self->fieldD8 = true;
}

extern "C" s32 AdvanceDogWalkAfterJump(MovingActor* self, StateEvent*) {
    if (AdvanceActorPath(&self->path, 0) == 1) {
        return 0;
    }
    BeginTimedDogMotion(self, 0x10, 10, 15);
    SendNotice(self);
    self->scheduled = false;
    return 0;
}

extern "C" s32 FinishDogWalkAfterJump(MovingActor* self, StateEvent*) {
    if (!self->path.active) {
        return 0;
    }
    SendNotice(self);
    self->scheduled = false;
    SelectNextDogMotion(self);
    return 0;
}

extern "C" void StartDogTargetTracking(MovingActor* self) {
    f32 speed = 3.0f * ActorSpeed(self->id).Get();
    self->Motion()->SetMode(0);
    self->Motion()->Play(7, speed);
    ActorPath* path = &self->path;
    Vec delta = GetPosition(path->index);
    Vec position = path->position;
    PSVECSubtract(&delta, &position, &delta);
    Turn(path, delta);
    path->step = speed / 30.0f;
    TrackActorPathTarget(path, path->index);
    path->active = false;
}

extern "C" s32 UpdateDogTargetTracking(MovingActor* self, StateEvent*) {
    Vec position = self->path.position;
    Vec target = GetPosition(self->path.index);
    Vec delta;
    Vec start = position;
    PSVECSubtract(&target, &start, &delta);
    Turn(&self->path, delta);
    SetHeading(&self->path, delta);
    if (CanDogReachTarget(self)) {
        if (ClassifyDogTargetDistance(self, 0, PSVECDistance(&position, &target)) != 2 &&
            AdvanceActorPath(&self->path, 0)) {
            return 0;
        }
    }
    SelectNextDogMotion(self);
    return 0;
}

extern "C" s32 HandleDogMotionEvent(MovingActor* self, MotionEvent* event) {
    switch (event->kind) {
    case 34: {
        s32 room = gSaveGame->rooms[0];
        Vec player = gSaveGame->positions[0];
        if (!gMapWorld->InFarm(room, &player)) {
            return 3;
        }
        s32 state = self->state;
        if (state == 6 || state == 37) {
            return 3;
        }
        if (self->scheduled == 1) {
            self->scheduled = 0;
            SetActorPathCollider(&self->path, self->fieldC4);
            self->fieldD8 = true;
        }
        self->sender = event->sender;
        ActorDestination* from = static_cast<ActorDestination*>(event->payload);
        self->path.room = from->room;
        Vec position;
        CopyVector(&position, &from->position);
        self->path.SetPosition(position);
        SetActorLocation(&Field<u8>(self, 0x30), self->path.room, self->path.position);
        BeginTimedDogMotion(self, 38, 2, 2);
        return 3;
    }
    case 4:
        self->sender = event->sender;
        BeginTimedDogMotion(self, 31, 10, 10);
        return 0;
    case 12:
        if (self->state == 33) {
            Field<bool>(gRuntimeState, 0x3F5) = false;
        }
        self->sender = event->sender;
        BeginTimedDogMotion(self, 27, 20, 20);
        return 0;
    case 16: {
        self->sender = event->sender;
        ActorMoveRequest* from = static_cast<ActorMoveRequest*>(event->payload);
        ActorMoveRequest& to = self->move;
        to.room = from->room;
        to.position = from->position;
        to.direction = from->direction;
        to.active = from->active;
        BeginTimedDogMotion(self, 29, 20, 20);
        return 0;
    }
    case 20: {
        self->sender = event->sender;
        ActorJumpRequest* request = static_cast<ActorJumpRequest*>(event->payload);
        self->jump = *request;
        BeginTimedDogMotion(self, 39, 20, 20);
        return 0;
    }
    default:
        return 3;
    }
}

static inline u32 RandomAngle() {
    return NextRandom() % (lbl_80348924 + 1);
}

static inline u8 InFarm(ActorPath* path, Vec current) {
    return gMapWorld->InFarm(path->room, &current);
}

extern "C" void BeginDogWander(MovingActor* self, s32 minimum, s32 maximum, f32 scale) {
    ActorPath* path = &self->path;
    path->step = scale * ActorSpeed(self->id).Get() / 30.0f;
    if (InFarm(path, path->position) == 1) {
        s32 angle = RandomAngle();
        s32 distance = minimum + NextRandom() % (maximum - minimum + 1);
        SetActorPathHeading(path, angle);
        SetActorPathTargetByHeading(path, path->room, angle, distance);
    } else {
        Vec position = path->position;
        Vec target = path->target;
        Vec delta;
        if (156.4f > position.x) {
            target.x = 162.3f;
            target.z = 154.1f;
        } else {
            target.x = 193.5f;
            target.z = 157.0f;
        }
        target.y = gMapWorld->RoomHeight(path->room, &target);
        PSVECSubtract(&position, &target, &delta);
        SetHeading(path, delta);
        SetActorPathTargetHeading(path, path->angle);
    }
    path->active = false;
}

extern "C" bool IsDogWithinActiveHours(MovingActor* self) {
    u32 hour = gClock->Hour();
    u32 minute = gClock->Minute();
    u32 start = self->startOffset;
    u32 startHour = 6 + start / 60;
    u32 startMinute = start % 60;
    if (hour < startHour) {
        return false;
    }
    if (hour == startHour && minute < startMinute) {
        return false;
    }
    u32 end = self->endOffset;
    u32 endHour = 21 + end / 60;
    u32 endMinute = end % 60;
    if (hour > endHour) {
        return false;
    }
    if (hour == endHour && minute > endMinute) {
        return false;
    }
    return true;
}

extern "C" void SelectNextDogMotion(MovingActor* self) {
    gClock->Hour();
    if (self->path.room == 1) {
        if (self->scheduled == 1) {
            if (!IsDogWithinActiveHours(self)) {
                BeginTimedDogMotion(self, 0x25, 10, 10);
                return;
            }
            s32 state = gWeather->State();
            u8 badWeather;
            if (state == 5 || state == 3 || state == 4) {
                badWeather = 1;
            } else {
                badWeather = 0;
            }
            if (badWeather == 1) {
                Turn(&self->path, unitZ);
                Face(self, self->path.direction);
                SelectDogBadWeatherMotion(self);
            } else {
                SelectDogFairWeatherMotion(self);
            }
        } else if (TryStartDogReaction(self) != 1) {
            SelectDogUnscheduledMotion(self);
        }
    }
}

static inline void ChooseMotion(MovingActor* self, u8 count, const u8* weights,
                                const MotionChoice* choices) {
    s32 maximum, minimum, state;
    RollDogMotionChoice(self, count, weights, choices, &state, &minimum, &maximum);
    BeginTimedDogMotion(self, state, minimum, maximum);
}

static inline void ByAffinity(const u8*& weights, s32 count, u8 affinity) {
    if (affinity >= 30) {
        if (affinity < 60) {
            weights += count;
        } else if (affinity < 80) {
            weights += count * 2;
        } else {
            weights += count * 3;
        }
    }
}

extern "C" bool SelectDogResidentReaction(MovingActor* self) {
    WorldPositions* data = gSaveGame;
    s32 actor = self->path.index;
    if (actor == 0) {
        return SelectDogFallbackReaction(self);
    }
    if (static_cast<u32>(actor) - 32 <= 1 || actor == 34) {
        return false;
    }
    if (actor > 36) {
        return false;
    }
    ResidentSave* resident = SavedResident(data, actor);
    s32 affinity = ResidentProfileValue(resident, self->id);
    s32 playerAffinity = ResidentProfileValue(resident, 0);
    if (playerAffinity + affinity > NextRandom() % (lbl_80348918 + 1)) {
        return SelectDogResidentAffinityMotion(self);
    }
    return SelectDogFallbackReaction(self);
}

extern "C" bool SelectDogResidentAffinityMotion(MovingActor* self) {
    WorldPositions* data = gSaveGame;
    s32 actor = self->path.index;
    const u8* weights = lbl_802565E0->weights;
    if (actor == 0) {
        return false;
    }
    if (static_cast<u32>(actor) - 32 <= 1 || actor == 34) {
        return false;
    }
    if (actor > 36) {
        return false;
    }
    ResidentSave* resident = SavedResident(data, actor);
    u8 affinity = ResidentProfileValue(resident, self->id);
    ByAffinity(weights, 6, affinity);
    ChooseMotion(self, 6, weights, lbl_802565E0->choices);
    return true;
}

extern "C" bool SelectDogFallbackReaction(MovingActor* self) {
    u8 affinity = 0;
    WorldPositions* data = gSaveGame;
    s32 actor = self->path.index;
    const u8* weights = lbl_80256654->weights;
    if (actor != 0) {
        if (static_cast<u32>(actor) - 32 <= 1 || actor == 34) {
            return false;
        }
        if (actor > 36) {
            return false;
        }
        ResidentSave* resident = SavedResident(data, actor);
        affinity = ResidentProfileValue(resident, self->id);
    }
    ByAffinity(weights, 5, affinity);
    ChooseMotion(self, 5, weights, lbl_80256654->choices);
    return true;
}

static inline const u8* ByState(const u8* weights, s32 count, u32 state) {
    switch (state) {
    case 0:
    case 1:
        break;
    case 2:
        weights += count;
        break;
    case 3:
        weights += count * 2;
        break;
    case 4:
        weights += count * 3;
        break;
    case 7:
        weights += count * 4;
        break;
    case 8:
        weights += count * 5;
        break;
    }
    return weights;
}

extern "C" void SelectDogBadWeatherMotion(MovingActor* self) {
    const u8* weights = ByState(lbl_80256770->weights, 11, self->state);
    ChooseMotion(self, 11, weights, lbl_80256770->choices);
}

extern "C" void SelectDogAnimalReaction(MovingActor* self, u8 flags) {
    const u8* weights = lbl_802567D0->weights;
    if (flags & 0x10) {
        weights += 8;
    } else if (flags & 2) {
        weights += 12;
    } else if (flags & 1) {
        weights += 12;
    } else if (flags & 0x20) {
        weights += 4;
    } else if (!(flags & 0x40) && !(flags & 8)) {
        weights += 12;
    }
    ChooseMotion(self, 4, weights, lbl_802567D0->choices);
}

extern "C" void SelectDogFairWeatherMotion(MovingActor* self) {
    const u8* weights = ByState(lbl_802568D0->weights, 10, self->state);
    ChooseMotion(self, 10, weights, lbl_802568D0->choices);
}

extern "C" void SelectDogUnscheduledMotion(MovingActor* self) {
    const u8* weights = ByState(lbl_80256A18->weights, 12, self->state);
    ChooseMotion(self, 12, weights, lbl_80256A18->choices);
}

extern "C" void SelectDogClosePlayerReaction(MovingActor* self) {
    Vec position = self->path.position;
    Vec target = gSaveGame->positions[0];
    PSVECDistance(&position, &target);
    ChooseMotion(self, 6, lbl_802565E0->weights, lbl_802565E0->choices);
}

static inline void SelectChoice(const MotionChoice* choices, s32 index, s32* state, s32* minimum,
                                s32* maximum) {
    const MotionChoice& choice = choices[index];
    s32 high, low;
    low = choice.minimum;
    high = choice.maximum;
    *state = choice.state;
    *minimum = low;
    *maximum = high;
}

extern "C" void RollDogMotionChoice(MovingActor*, u8 count, const u8* weights, const MotionChoice* choices,
                            s32* state, s32* minimum, s32* maximum) {
    s32 roll = NextRandom() % (lbl_8034891C + 1);
    s32 cumulative = 0;
    u32 chance;
    const u8* weight = weights;
    for (s32 i = 0; i < count; ++i, ++weight) {
        chance = *weight;
        if (chance) {
            cumulative += chance;
            if (cumulative > roll) {
                SelectChoice(choices, i, state, minimum, maximum);
                return;
            }
        }
    }
    s32 index = count - 1;
    const MotionChoice& choice = choices[index];
    s32 low = choice.minimum;
    s32 high = choice.maximum;
    *state = choice.state;
    *minimum = low;
    *maximum = high;
}
