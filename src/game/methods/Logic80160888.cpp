#include "game/ActorModel.h"
#include "game/ActorSpeed.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Location.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/states/VariantMotionStates.h"

typedef VariantMotionStates Owner;

StateEntry<VariantMotionStates, 5, s32 (VariantMotionStates::*)(s32)> variantMotionStatesTable[] = {
    {&Owner::StartVariant1, {&Owner::AdvanceCatWander, &Owner::CheckCatWanderEnd, &Owner::fn_80160D68, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant0, {&Owner::fn_80160DF8, &Owner::CheckCatVariant0Timeout, &Owner::fn_80160E48, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant2, {&Owner::fn_80160ED8, &Owner::CheckCatVariant2Timeout, &Owner::fn_80160F28, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant4, {&Owner::fn_80160FB8, &Owner::CheckCatVariant4Timeout, &Owner::fn_80161008, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant5, {&Owner::fn_80161098, &Owner::CheckCatVariant5Timeout, &Owner::fn_801610E8, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant6, {&Owner::fn_80161178, &Owner::CheckCatVariant6Timeout, &Owner::fn_801611C8, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant7, {&Owner::fn_80161258, &Owner::CheckCatVariant7Timeout, &Owner::fn_801612B4, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant8, {&Owner::fn_80161344, &Owner::CheckCatVariant8Timeout, &Owner::fn_801613A0, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant9, {&Owner::fn_80161430, &Owner::CheckCatVariant9Timeout, &Owner::fn_80161480, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant12, {&Owner::fn_80161520, &Owner::CheckCatVariant12Timeout, &Owner::fn_80161570, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant13, {&Owner::fn_80161610, &Owner::CheckCatVariant13Timeout, &Owner::fn_80161660, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant14, {&Owner::fn_801616F0, &Owner::CheckCatVariant14Timeout, &Owner::fn_80161740, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant3, {&Owner::AdvanceFastCatWander, &Owner::CheckFastCatWanderEnd, &Owner::fn_80161878, &Owner::HandleCatMotionRequest}},
    {&Owner::StartCatRetreat, {&Owner::AdvanceCatRetreat, &Owner::CheckCatRetreatEnd, &Owner::fn_80161B5C, &Owner::HandleCatMotionRequest}},
    {&Owner::StartDelayedCatWalk, {&Owner::AdvanceDelayedCatWalk, &Owner::UpdateDelayedCatWalk, &Owner::fn_80161F24, &Owner::HandleCatMotionRequest}},
    {&Owner::StartCatTargetReaction, {&Owner::fn_801620F0, &Owner::FinishCatTargetReaction, &Owner::fn_8016215C, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant2Alt, {&Owner::fn_801621EC, &Owner::fn_801621F4, &Owner::fn_801621FC, &Owner::HandleCatMotionRequest}},
    {&Owner::StartCatFoodApproach, {&Owner::AdvanceCatFoodApproach, &Owner::CheckCatFoodAvailability, &Owner::fn_801625B4, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant10, {&Owner::fn_801629B8, &Owner::CheckCatCarryLimit, &Owner::fn_80162A08, &Owner::HandleCatMotionRequest}},
    {&Owner::PrepareCatPickup, {&Owner::fn_80162AF8, &Owner::fn_80162B00, &Owner::fn_80162B08, &Owner::AdvanceCatPickupOrPutDown}},
    {&Owner::StartCatPickupMotion, {&Owner::fn_80162BC8, &Owner::EnterCarriedCatState, &Owner::fn_80162C00, &Owner::IgnoreCatMotionRequest}},
    {&Owner::ResumeVariant10, {&Owner::fn_80162C90, &Owner::TickVariant2, &Owner::fn_80162D20, &Owner::AdvanceCatPickupOrPutDown}},
    {&Owner::PlaceCarriedCat, {&Owner::fn_80162E40, &Owner::FinishCatPutDown, &Owner::fn_80162EAC, &Owner::IgnoreCatMotionRequest}},
    {&Owner::FacePlayerForCatOffer, {&Owner::fn_80162F9C, &Owner::fn_80162FA4, &Owner::fn_80162FAC, &Owner::AdvanceCatOfferOrJump}},
    {&Owner::ResumeVariant13, {&Owner::fn_80163044, &Owner::fn_8016304C, &Owner::FinishCatOfferReaction, &Owner::IgnoreCatMotionRequest}},
    {&Owner::StartVariant11, {&Owner::fn_80162658, &Owner::fn_80162660, &Owner::TickCatFeedingDelay, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant11_1, {&Owner::CheckCatFeedingTimeout, &Owner::fn_80162790, &Owner::fn_80162798, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant11_2, {&Owner::fn_80162828, &Owner::FinishCatFeeding, &Owner::fn_80162910, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant17, {&Owner::fn_80162AB8, &Owner::fn_80162AC0, &Owner::fn_80162AC8, &Owner::HandleCatMotionRequest}},
    {&Owner::fn_8016312C, {&Owner::fn_80163130, &Owner::fn_80163138, &Owner::fn_80163140, &Owner::AdvanceCatOfferOrJump}},
    {&Owner::StartCatJump, {&Owner::UpdateCatJump, &Owner::CheckCatLanding, &Owner::fn_801633F4, &Owner::IgnoreCatMotionRequest}},
    {&Owner::StartCatWalkAfterLanding, {&Owner::AdvanceCatWalkAfterLanding, &Owner::CheckCatWalkArrivalAfterLanding, &Owner::fn_801636EC, &Owner::IgnoreCatMotionRequest}},
    {&Owner::StartCatTargetApproach, {&Owner::UpdateCatTargetApproach, &Owner::fn_801639D8, &Owner::fn_801639E0, &Owner::HandleCatMotionRequest}},
    {&Owner::StartVariant5Alt, {&Owner::fn_80163A70, &Owner::CheckCatVariant5AltTimeout, &Owner::fn_80163AC0, &Owner::HandleCatMotionRequest}},
};

struct MotionSave {
    enum { PositionOffset = 0x29C78 };

    u8 data[PositionOffset];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

struct MotionPose {
    s32 room;
    Vec position;
    Vec direction;
    u8 data1C[0x10];
    Vec heading;
    f32 speed;
    bool active;
    bool field3D;
    u8 field3E[2];
    s32 field40;
    s32 angle;
    s32 targetAngle;
    s32 field4C;
    s32 target;

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }

    Vec Heading() const {
        return heading;
    }

    void SetPosition(Vec value) {
        position = value;
    }
};

struct MotionActor : VariantMotion {
    u8 data1C8[0x18];
    s32 state;
    s32 nextState;
    u32 affinity;
    u32 counter;
    u32 limit;
    u32 threshold;
    u32 elapsed;
    u8 flags;
    bool busy;
    bool field1FE;
    GameTime waitUntil;

    MotionPose& Pose() {
        return *reinterpret_cast<MotionPose*>(&field188);
    }

    Vec& Position() {
        return Field<Vec>(this, 0x4C);
    }

    Vec& Direction() {
        return Field<Vec>(this, 0x58);
    }

    MapObjectBase& Collision() {
        return *reinterpret_cast<MapObjectBase*>(fieldC4);
    }

    u8 Mode() const {
        return Field<u8>(this, 0xFC);
    }
};

struct MotionEvent {
    s32 sender;
    s32 type;
    s32 parameter;
    s32 state;
    s32 recipient;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    MotionEvent(s32 actor, s32 receiver)
        : sender(actor), type(0x1C), parameter(0), state(0), recipient(receiver), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~MotionEvent() {}
};

struct MotionRequest {
    s32 sender;
    s32 kind;
    const void* data;
};

struct MotionPlacement {
    s32 room;
    Vec position;
    Vec direction;
    bool active;
};

struct MotionPath {
    Vec position;
    Vec direction;
    f32 speed;
};

struct MotionChoice {
    s32 state, start, end;
};

struct MotionChoices {
    const MotionChoice* entries;
    const u8* weights;
};

extern "C" {
extern MotionSave* gSaveGame;
extern void* gRuntimeState;
extern s32 lbl_803488B0;
extern s32 lbl_803488B4;
extern s32 lbl_803488B8;
extern s32 lbl_803488BC;
extern s32 lbl_803488C0;
extern s32 lbl_803488C4;
extern s32 lbl_803488C8;
extern const MotionChoices lbl_802564A0[];

void SetActorPosition(void*, const Vec*);
s32 SendActorMessage(const MotionEvent&);
void StartItemMotion(Vec*, const Vec*);
void StepItemMotionToGround(Vec*);
MotionPose* GetSavedPetSpawn(s32);
void SetPetMotionState(MotionActor*, s32, s32, s32);
void PlayPetMotionSound(VariantMotion*);
void SetActorPathHeading(MotionPose*, s32);
void TrackActorPathTarget(MotionPose*, s32);
void SetActorPathTargetByHeading(MotionPose*, s32, s32, f32);
void SetActorPathDestination(MotionPose*, s32, Vec);
u8 AdvanceActorPath(MotionPose*, u8);
void SetActorPathCollider(MotionPose*, MapObjectBase*);
u8 IsWithinActorPathRadius(MotionPose*, Vec, Vec, f32);
s32 CalculateActorPathHeading(MotionPose*, Vec);
void SelectNextCatMotion(MotionActor*);
void SelectWeightedCatMotion(MotionActor*);
void RollCatMotionChoice(MotionActor*, u8, const u8*, const MotionChoice*, s32*, s32*, s32*);
void SelectCatAffinityMotion(MotionActor*);
bool IsCurrentMotionFinished(void*);

bool CanCatReachTarget(MotionActor*);
s32 ClassifyCatTargetDistance(MotionActor*, f32, bool);

static inline void SetHeading(MotionActor* actor, Vec heading) {
    actor->Pose().direction = heading;
    actor->Pose().angle = CalculateActorPathHeading(&actor->Pose(), heading);
}

static inline void Turn(MotionPose& pose, Vec heading) {
    pose.direction = heading;
    pose.angle = CalculateActorPathHeading(&pose, heading);
}

static inline void SetTargetHeading(MotionActor* actor, Vec heading) {
    actor->Pose().heading = heading;
    actor->Pose().targetAngle = CalculateActorPathHeading(&actor->Pose(), heading);
}

void StartCatRetreat(MotionActor* actor, s32) {
    actor->SetMode(3);
    actor->Play(1, 0, ActorSpeed(actor->id).Get());
    MotionPose& pose = Field<MotionPose>(actor, 0x188);
    s32 steps;
    if (pose.room == 1) {
        steps = 2 + NextRandom() % (lbl_803488B0 + 1);
    } else {
        steps = 1 + NextRandom() % (lbl_803488B4 + 1);
    }
    f32 distance = steps;
    const Vec* other = &gSaveGame->positions[pose.target];
    Vec target = *other;
    Vec start = pose.Position();
    PSVECSubtract(&start, &target, &target);
    Turn(pose, target);
    s32 angle = pose.angle;
    angle -= 90;
    angle += NextRandom() % (lbl_803488B8 + 1);
    SetActorPathHeading(&pose, angle);
    pose.speed = 2.0f * ActorSpeed(actor->id).Get() / 30.0f;
    SetActorPathTargetByHeading(&pose, pose.room, pose.targetAngle, distance);
    pose.active = false;
}

static inline const Vec& SavedPosition(s32 index) {
    index = index * sizeof(Vec) + MotionSave::PositionOffset;
    return Field<Vec>(gSaveGame, index);
}

void StartDelayedCatWalk(MotionActor* actor, s32) {
    actor->active = true;
    actor->SetMode(5);
    actor->Play(15, 0, ActorSpeed(actor->id).Get());
    Vec target = SavedPosition(actor->Pose().target);
    Vec start = actor->Pose().Position();
    PSVECSubtract(&target, &start, &target);
    SetHeading(actor, target);
    actor->Direction() = actor->Pose().Direction();
    actor->timer = 0;
}

s32 UpdateDelayedCatWalk(MotionActor* actor, StateEvent*) {
    MotionPose& pose = Field<MotionPose>(actor, 0x188);
    switch (static_cast<s32>(actor->timer)) {
    case 0: {
        if (actor->waitUntil > *gClock) {
            return 0;
        }
        s32 angle = pose.angle;
        angle -= 90;
        angle += NextRandom() % (lbl_803488BC + 1);
        SetActorPathHeading(&pose, angle);
        s32 steps;
        if (pose.room == 1) {
            steps = 2 + NextRandom() % (lbl_803488C0 + 1);
        } else {
            steps = 1 + NextRandom() % (lbl_803488C4 + 1);
        }
        f32 distance = steps;
        pose.speed = 2.0f * ActorSpeed(actor->id).Get() / 30.0f;
        SetActorPathTargetByHeading(&pose, pose.room, angle, distance);
        pose.active = false;
        actor->SetMode(5);
        actor->Play(3, 0, ActorSpeed(actor->id).Get());
        actor->timer++;
        break;
    }
    case 1:
        if (actor->active) {
            SelectNextCatMotion(actor);
        }
        break;
    default:
        SelectNextCatMotion(actor);
        break;
    }
    return 0;
}

void StartCatTargetReaction(MotionActor* actor, s32) {
    actor->active = true;
    actor->SetMode(0);
    if (actor->nextState == 2) {
        ActorSpeed speed(actor->id);
        actor->Play(13, 0, 3.0f * speed.Get());
    } else {
        ActorSpeed speed(actor->id);
        actor->Play(12, 0, 3.0f * speed.Get());
    }
    Vec target = SavedPosition(actor->Pose().target);
    Vec start = actor->Pose().Position();
    PSVECSubtract(&target, &start, &target);
    SetHeading(actor, target);
    actor->Direction() = actor->Pose().Direction();
    PlayPetMotionSound(actor);
}

void StartCatFoodApproach(MotionActor* actor, s32) {
    actor->SetMode(0);
    actor->Play(1, 0, ActorSpeed(actor->id).Get());
    Vec target = GetSavedPetSpawn(1)->position;
    target.y = gMapWorld->RoomHeight(1, &target);
    Vec goal = target;
    Vec start = actor->Pose().Position();
    PSVECSubtract(&target, &start, &target);
    MotionPose& pose = Field<MotionPose>(actor, 0x188);
    pose.speed = ActorSpeed(actor->id).Get() / 30.0f;
    Turn(pose, target);
    SetActorPathDestination(&pose, pose.room, goal);
    pose.active = false;
}

s32 AdvanceCatFoodApproach(MotionActor* actor, StateEvent*) {
    AdvanceActorPath(&actor->Pose(), 0);
    Vec start, target;
    start = actor->Pose().Position();
    target = GetSavedPetSpawn(1)->position;
    target.y = start.y;
    if (IsWithinActorPathRadius(&actor->Pose(), start, target, 0.9f) == 1) {
        PSVECSubtract(&target, &start, &target);
        SetHeading(actor, target);
        actor->Direction() = target;
        if (Field<bool>(gRuntimeState, 0x3F5)) {
            return 0;
        }
        if (Field<u8>(gSaveGame, 0x299AA) != 1) {
            return 0;
        }
        SetPetMotionState(actor, 25, 10, 10);
    }
    return 0;
}

void StartCatPickupMotion(MotionActor* actor, s32) {
    actor->Play(10, 1, ActorSpeed(actor->id).Get());
    actor->active = true;
    actor->Pose().SetPosition(gSaveGame->positions[0]);
}

void PlaceCarriedCat(MotionActor* actor, s32) {
    Vec position = Field<Vec>(actor, 0x108);
    actor->Collision().Move(&position, &actor->Position(), &position);
    SetActorPosition(&Field<u8>(actor, 0x30), &position);
    actor->Direction() = Field<Vec>(actor, 0x114);
    actor->active = true;
    actor->Pose().SetPosition(position);
    SetHeading(actor, Field<Vec>(actor, 0x114));
    actor->timer = 0;
    actor->fieldD8 = true;
    SetActorPathCollider(&actor->Pose(), &actor->Collision());
}

void FacePlayerForCatOffer(MotionActor* actor, s32) {
    SetActorPathDestination(&actor->Pose(), actor->Pose().room, gSaveGame->positions[0]);
    actor->Pose().field3D = false;
    SetHeading(actor, actor->Pose().Heading());
    actor->Direction() = actor->Pose().Direction();
}

static inline void NotifyMotionEnd(MotionActor* actor) {
    s32 recipient = Field<s32>(actor, 0x100);
    SendActorMessage(MotionEvent(Field<s32>(Field<void*>(actor, 0x14), 4), recipient));
}

s32 FinishCatOfferReaction(MotionActor* actor, StateEvent*) {
    if (!IsCurrentMotionFinished(&Field<u8>(actor->model, 0x54))) {
        return 0;
    }
    SetPetMotionState(actor, actor->nextState, 10, 10);
    NotifyMotionEnd(actor);
    return 0;
}

static inline Vec JumpGravity() {
    Vec gravity = {0.0f, -0.016f, 0.0f};
    return gravity;
}

void StartCatJump(MotionActor* actor, s32) {
    Vec delta, start;
    MtxPtr matrix = Field<ActorModel*>(actor->model, 0x14)->object->Matrix();
    Vec position = {0.0f, 0.0f, 0.0f};
    position.x = matrix[0][3];
    position.y = matrix[1][3];
    position.z = matrix[2][3];
    start = position;
    PSVECSubtract(&Field<Vec>(actor, 0x124), &start, &delta);
    delta.y = 0.0f;
    PSVECNormalize(&delta, &delta);
    SetHeading(actor, delta);
    actor->Direction() = delta;
    PSVECScale(&delta, &delta, 0.055f);
    delta.y = 0.125f;
    StartItemMotion(reinterpret_cast<Vec*>(actor->fieldDC + 0x64), &start);
    Field<Vec>(actor, 0x14C) = delta;
    Field<Vec>(actor, 0x158) = JumpGravity();
    actor->SetMode(0);
    actor->Play(1, 0, ActorSpeed(actor->id).Get());
    Field<bool>(actor->model, 0x15C) = false;
    actor->Pose().SetPosition(Field<Vec>(actor, 0x140));
}

s32 UpdateCatJump(MotionActor* actor, StateEvent*) {
    StepItemMotionToGround(reinterpret_cast<Vec*>(actor->fieldDC + 0x64));
    actor->Pose().SetPosition(Field<Vec>(actor, 0x140));
    return 0;
}

void StartCatWalkAfterLanding(MotionActor* actor, s32) {
    actor->SetMode(0);
    actor->Play(1, 0, ActorSpeed(actor->id).Get());
    MotionPose& pose = Field<MotionPose>(actor, 0x188);
    pose.speed = ActorSpeed(actor->id).Get() / 30.0f;
    Turn(pose, Field<Vec>(actor, 0x130));
    SetActorPathTargetByHeading(&pose, pose.room, pose.angle, Field<f32>(actor, 0x13C));
    pose.active = false;
    SetActorPathCollider(&pose, &actor->Collision());
    actor->fieldD8 = true;
}

s32 AdvanceCatWalkAfterLanding(MotionActor* actor, StateEvent*) {
    if (AdvanceActorPath(&actor->Pose(), 0) == 1) {
        return 0;
    }
    SetPetMotionState(actor, 12, 10, 15);
    NotifyMotionEnd(actor);
    return 0;
}

s32 CheckCatWalkArrivalAfterLanding(MotionActor* actor, StateEvent*) {
    if (!actor->active) {
        return 0;
    }
    NotifyMotionEnd(actor);
    SelectNextCatMotion(actor);
    return 0;
}

void StartCatTargetApproach(MotionActor* actor, s32) {
    f32 speed = ActorSpeed(actor->id).Get();
    actor->SetMode(0);
    actor->Play(1, 0, speed);
    MotionPose& pose = Field<MotionPose>(actor, 0x188);
    Vec target = SavedPosition(pose.target);
    Vec start = pose.Position();
    PSVECSubtract(&target, &start, &target);
    Turn(pose, target);
    pose.speed = speed / 30.0f;
    TrackActorPathTarget(&pose, pose.target);
    pose.active = false;
}

s32 UpdateCatTargetApproach(MotionActor* actor, StateEvent*) {
    Vec start = actor->Pose().position;
    Vec target = SavedPosition(actor->Pose().target);
    Vec delta;
    Vec current = start;
    PSVECSubtract(&target, &current, &delta);
    SetHeading(actor, delta);
    SetTargetHeading(actor, delta);
    if (CanCatReachTarget(actor) && ClassifyCatTargetDistance(actor, PSVECDistance(&start, &target), false) != 2 &&
        AdvanceActorPath(&actor->Pose(), 0)) {
        return 0;
    }
    SelectCatAffinityMotion(actor);
    actor->field1FE = true;
    return 0;
}

s32 HandleCatMotionRequest(MotionActor* actor, const MotionRequest* event) {
    switch (event->kind) {
    case 4:
        Field<s32>(actor, 0x100) = event->sender;
        SetPetMotionState(actor, 23, 10, 10);
        return 0;
    case 12:
        if (actor->state == 25 || actor->state == 26 || actor->state == 27) {
            Field<bool>(gRuntimeState, 0x3F5) = false;
        }
        Field<s32>(actor, 0x100) = event->sender;
        SetPetMotionState(actor, 19, 20, 20);
        return 0;
    case 16:
        Field<s32>(actor, 0x100) = event->sender;
        Field<MotionPlacement>(actor, 0x104) = *static_cast<const MotionPlacement*>(event->data);
        SetPetMotionState(actor, 21, 20, 20);
        return 0;
    case 20:
        Field<s32>(actor, 0x100) = event->sender;
        Field<MotionPath>(actor, 0x124) = *static_cast<const MotionPath*>(event->data);
        SetPetMotionState(actor, 29, 20, 20);
        return 0;
    default:
        return 3;
    }
}

void SelectWeightedCatMotion(MotionActor* actor) {
    s32 index = actor->id - 41;
    const u8* weights = lbl_802564A0[index].weights;
    switch (actor->state) {
    case 1:
        break;
    case 2:
        weights += 11;
        break;
    case 3:
        weights += 22;
        break;
    case 4:
        weights += 33;
        break;
    }
    s32 next, start, end;
    RollCatMotionChoice(actor, 13, weights, lbl_802564A0[index].entries, &next, &start, &end);
    SetPetMotionState(actor, next, start, end);
}

void RollCatMotionChoice(MotionActor*, u8 count, const u8* weights, const MotionChoice* choices, s32* state,
                 s32* start, s32* end) {
    s32 roll = NextRandom() % (lbl_803488C8 + 1);
    s32 total = 0;
    const u8* weightTable = weights;
    for (s32 i = 0; i < count; i++, ++weightTable) {
        s32 first, last;
        const u8 weight = *weightTable;
        if (weight != 0) {
            total += weight;
            if (total > roll) {
                const MotionChoice* choice = &choices[i];
                s32 next = choice->state;
                first = choice->start;
                last = choice->end;
                *state = next;
                *start = first;
                *end = last;
                return;
            }
        }
    }
    s32 index = count - 1;
    const MotionChoice* choice = &choices[index];
    s32 next = choice->state;
    s32 first = choice->start;
    s32 last = choice->end;
    *state = next;
    *start = first;
    *end = last;
}

bool CanCatReachTarget(MotionActor* actor) {
    s32 room = actor->Pose().room;
    Vec here = actor->Pose().Position();
    s32 otherRoom = gSaveGame->rooms[actor->Pose().target];
    const Vec* other = &gSaveGame->positions[actor->Pose().target];
    Vec there = *other;
    if (room != otherRoom) {
        return false;
    }
    if (room == 1 && (!gMapWorld->InFarm(room, &here) || !gMapWorld->InFarm(otherRoom, &there))) {
        return false;
    }
    if (gMapWorld->CameraRegion(otherRoom, &there) != -1) {
        return false;
    }
    if (InMap2(gMapWorld, 1, &here) == true) {
        if (!InMap2(gMapWorld, 1, &there)) {
            return false;
        }
    } else if (InMap2(gMapWorld, 1, &there) == true) {
        return false;
    }
    return true;
}

s32 ClassifyCatTargetDistance(MotionActor* actor, f32 distance, bool close) {
    u8 level = actor->affinity < 70 ? 0 : actor->affinity < 90 ? 1 : 2;
    f32 ranges[3] = {4.0f, 5.0f, 6.0f};
    f32 limit = actor->affinity < 50 ? 100.0f : ranges[level];
    if (limit < distance) {
        return 2;
    }
    if (close && 1.5f >= distance) {
        return 0;
    }
    return 1;
}
}
