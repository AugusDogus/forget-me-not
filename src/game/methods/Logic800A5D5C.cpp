#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/RideAnimal.h"
#include "game/Scene.h"
#else
#include "game/AnimalAction.h"
#endif
#include "game/AnimalMovement.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FieldActor.inl"
#include "game/GameTime.h"
#include "game/Item.h"
#include "game/MapWorld.h"
#include "game/RoomGroup.h"
#include "game/State.h"
#include "game/states/AnimalStates800AA700.h"

Vec AnimalStates800AA700North = axisNorth;
Vec AnimalStates800AA700South = axisSouth;
Vec AnimalStates800AA700West = axisWest;
Vec AnimalStates800AA700East = axisEast;

typedef AnimalStates800AA700 Owner;

CommandStateEntry<AnimalStates800AA700> animalStates800AA700Table[] = {
    {&Owner::BeginHorseRoaming, &Owner::AdvanceRoamingHorse, &Owner::ResolveHorseTravelAction, &Owner::fn_800A8110, &Owner::HandleHorseInteraction},
    {&Owner::StartHorseCommandMotion, &Owner::fn_800A816C, &Owner::FinishHorseCommandMotion, &Owner::fn_800A81B8, &Owner::HandleHorseInteraction},
    {&Owner::BeginHorseIllnessRest, &Owner::UpdateRestingHorseIllness, &Owner::CheckHorseIllnessRestTimer, &Owner::fn_800A82CC, &Owner::HandleHorseInteraction},
    {&Owner::EnterHorseIdle, &Owner::fn_800A8330, &Owner::ChooseHorseIdleAction, &Owner::fn_800A8390, &Owner::HandleHorseInteraction},
    {&Owner::BeginHorseStaminaRest, &Owner::fn_800A83F4, &Owner::UpdateHorseStaminaRest, &Owner::fn_800A8434, &Owner::HandleHorseInteraction},
    {&Owner::BeginHorseAutoFeeding, &Owner::NotifyHorseFeedSource, &Owner::FinishHorseAutoFeeding, &Owner::fn_800A8624, &Owner::HandleHorseInteraction},
    {&Owner::PlayHorseArrivalAction, &Owner::fn_800A88CC, &Owner::FinishHorseArrivalAction, &Owner::fn_800A8918, &Owner::HandleHorseInteraction},
    {&Owner::BeginHorseFeedFallback, &Owner::fn_800A8970, &Owner::AdvanceHorseFeedFallback, &Owner::fn_800A89B8, &Owner::HandleHorseInteraction},
    {&Owner::PlayHorseFeedFallbackReaction, &Owner::fn_800A8A00, &Owner::FinishHorseFeedFallbackReaction, &Owner::fn_800A8A4C, &Owner::HandleHorseInteraction},
    {&Owner::BeginHorsePlayerApproach, &Owner::AdvanceHorsePlayerApproach, &Owner::FinishHorsePlayerApproach, &Owner::fn_800A88A4, &Owner::HandleHorseInteraction},
    {&Owner::EnterHorseRidingMotion, &Owner::UpdateHorseRiding, &Owner::CheckHorseRidingTransitions, &Owner::fn_800AD140, &Owner::HandleMountedHorseMessage},
    {&Owner::StartHorseReverse, &Owner::UpdateHorseReverse, &Owner::CheckHorseReverseStop, &Owner::fn_800AD2E0, &Owner::IgnoreHorseStateMessage},
    {&Owner::StartMountedHorseTurn, &Owner::UpdateMountedHorseTurn, &Owner::ResolveMountedHorseTurn, &Owner::fn_800AD55C, &Owner::IgnoreHorseStateMessage},
    {&Owner::EnterMountedIdle, &Owner::fn_800AD638, &Owner::CheckMountedIdleInput, &Owner::fn_800AD6BC, &Owner::HandleMountedHorseMessage},
    {&Owner::StartMountedJump, &Owner::UpdateMountedJump, &Owner::CheckMountedLanding, &Owner::fn_800AD87C, &Owner::IgnoreHorseStateMessage},
    {&Owner::StartHorseBraking, &Owner::UpdateHorseBraking, &Owner::CheckHorseBrakingStop, &Owner::fn_800AD960, &Owner::IgnoreHorseStateMessage},
    {&Owner::StartMountedHorseReaction, &Owner::fn_800AD9C8, &Owner::FinishMountedHorseReaction, &Owner::fn_800ADA14, &Owner::IgnoreHorseStateMessage},
    {&Owner::HoldHorseForBlockedDismount, &Owner::fn_800ADA9C, &Owner::fn_800ADA9C, &Owner::fn_800ADAA0, &Owner::HandleMountedHorseMessage},
    {&Owner::PrepareMountedHorsePetting, &Owner::fn_800ADB00, &Owner::fn_800ADB04, &Owner::fn_800ADB08, &Owner::AdvanceHorseCareAction},
    {&Owner::PlayMountedHorsePetReaction, &Owner::fn_800ADB54, &Owner::FinishMountedHorsePetting, &Owner::fn_800ADBA0, &Owner::IgnoreHorseStateMessage},
    {&Owner::PauseRidingForScene, &Owner::fn_800ADC58, &Owner::ResumeRidingAfterScene, &Owner::fn_800ADCD0, &Owner::IgnoreHorseStateMessage},
    {&Owner::PauseRidingForEvent, &Owner::fn_800ADD88, &Owner::ResumeRidingAfterEvent, &Owner::fn_800ADE50, &Owner::IgnoreHorseStateMessage},
    {&Owner::fn_800A97D4, &Owner::fn_800A97D8, &Owner::fn_800A97DC, &Owner::fn_800A97E0, &Owner::AdvanceHorseCareAction},
    {&Owner::PlayHorseMedicineReaction, &Owner::fn_800A9808, &Owner::FinishHorseMedicineReaction, &Owner::fn_800A9830, &Owner::IgnoreHorseStateMessage},
    {&Owner::ResetHorseDialogueStep, &Owner::fn_800A8A5C, &Owner::fn_800A8A60, &Owner::fn_800A8A64, &Owner::AdvanceHorseTalkOrItemAction},
    {&Owner::OpenNextHorseDialogue, &Owner::fn_800A8AEC, &Owner::AdvanceHorseDialogue, &Owner::fn_800A8BC4, &Owner::IgnoreHorseStateMessage},
    {&Owner::PlayHorseTalkReaction, &Owner::fn_800A8C10, &Owner::FinishHorseTalkReaction, &Owner::fn_800A8C5C, &Owner::IgnoreHorseStateMessage},
    {&Owner::ResetHorseDialogueStep, &Owner::fn_800A8A5C, &Owner::fn_800A8A60, &Owner::fn_800A8A64, &Owner::AdvanceHorseTalkOrItemAction},
    {&Owner::OpenNextHorseDialogue, &Owner::fn_800A8AEC, &Owner::AdvanceHorseDialogue, &Owner::fn_800A8BC4, &Owner::IgnoreHorseStateMessage},
    {&Owner::fn_800A8C60, &Owner::fn_800A8C64, &Owner::ResumeHorseAfterRestDialogue, &Owner::fn_800A8C8C, &Owner::IgnoreHorseStateMessage},
    {&Owner::fn_800A8C90, &Owner::fn_800A8C94, &Owner::fn_800A8C98, &Owner::fn_800A8C9C, &Owner::AdvanceHorseCareAction},
    {&Owner::PlayHorsePetReaction, &Owner::fn_800A8CE8, &Owner::fn_800A8CEC, &Owner::FinishHorsePetReaction, &Owner::IgnoreHorseStateMessage},
    {&Owner::PrepareHorseForWashing, &Owner::fn_800A8D84, &Owner::fn_800A8D88, &Owner::fn_800A8D8C, &Owner::AdvanceHorseCareAction},
    {&Owner::StartHorseWashMotion, &Owner::fn_800A8DDC, &Owner::AdvanceHorseWashing, &Owner::fn_800A8E24, &Owner::IgnoreHorseStateMessage},
    {&Owner::ApplyHorseWashResult, &Owner::fn_800A8EB0, &Owner::FinishHorseWashing, &Owner::fn_800A8EFC, &Owner::IgnoreHorseStateMessage},
    {&Owner::PrepareHorseForBrushing, &Owner::fn_800A8F4C, &Owner::fn_800A8F50, &Owner::fn_800A8F54, &Owner::AdvanceHorseCareAction},
    {&Owner::PlayHorseBrushReaction, &Owner::fn_800A8F9C, &Owner::FinishHorseBrushing, &Owner::fn_800A8FE8, &Owner::IgnoreHorseStateMessage},
    {&Owner::fn_800A8FEC, &Owner::fn_800A8FF0, &Owner::fn_800A8FF4, &Owner::fn_800A8FF8, &Owner::AdvanceHorseTalkOrItemAction},
    {&Owner::PlayHorseShownItemReaction, &Owner::fn_800A9040, &Owner::fn_800A9044, &Owner::FinishHorseShownItemReaction, &Owner::IgnoreHorseStateMessage},
    {&Owner::PrepareHorseForHandFeeding, &Owner::fn_800A9158, &Owner::fn_800A915C, &Owner::fn_800A9160, &Owner::AdvanceHorseTalkOrItemAction},
    {&Owner::BeginHorseHandFeeding, &Owner::fn_800A91BC, &Owner::fn_800A91C0, &Owner::FinishHorseHandFeeding, &Owner::IgnoreHorseStateMessage},
    {&Owner::BeginHorseMountCamera, &Owner::UpdateHorseMountCamera, &Owner::fn_800A9440, &Owner::fn_800A9444, &Owner::FinishHorseMount},
    {&Owner::fn_800A9448, &Owner::fn_800A944C, &Owner::fn_800A948C, &Owner::fn_800A9490, &Owner::IgnoreHorseStateMessage},
    {&Owner::BeginHorseDismountCamera, &Owner::UpdateHorseDismountCamera, &Owner::fn_800A95E0, &Owner::fn_800A95E4, &Owner::FinishHorseDismount},
    {&Owner::fn_800A95E8, &Owner::fn_800A95EC, &Owner::fn_800A962C, &Owner::fn_800A9630, &Owner::IgnoreHorseStateMessage},
    {&Owner::fn_800A9734, &Owner::fn_800A9738, &Owner::fn_800A973C, &Owner::fn_800A9740, &Owner::AdvanceHorseCareAction},
    {&Owner::StartHorseAnnoyanceReaction, &Owner::fn_800A9784, &Owner::FinishHorseAnnoyanceReaction, &Owner::fn_800A97D0, &Owner::IgnoreHorseStateMessage},
    {&Owner::fn_800A9634, &Owner::fn_800A9638, &Owner::fn_800A963C, &Owner::fn_800A9640, &Owner::AdvanceHorseTalkOrItemAction},
    {&Owner::PlayHorseFeedOfferReaction, &Owner::fn_800A9668, &Owner::fn_800A966C, &Owner::FinishHorseFeedOfferReaction, &Owner::IgnoreHorseStateMessage},
    {&Owner::StartGuidingHorse, &Owner::UpdateGuidedHorse, &Owner::fn_800A994C, &Owner::CheckGuidedHorseExit, &Owner::HandleHorseGuideMessage},
    {&Owner::StartHorseGuideTurnDelay, &Owner::TickHorseGuideTurnDelay, &Owner::CheckHorseGuideTurnDelay, &Owner::fn_800A9A94, &Owner::HandleHorseGuideMessage},
    {&Owner::StartHorseGuideTurn, &Owner::UpdateHorseGuideTurn, &Owner::CheckHorseGuideTurnTimeout, &Owner::fn_800A9B80, &Owner::HandleHorseGuideTurnMessage},
    {&Owner::RequestDoorOpenForHorse, &Owner::MoveHorseToDoor, &Owner::CheckHorseDoorArrival, &Owner::fn_800A9CCC, &Owner::IgnoreHorseStateMessage},
    {&Owner::StartHorseDoorCrossing, &Owner::UpdateHorseDoorCrossing, &Owner::FinishHorseRoomChange, &Owner::fn_800AA024, &Owner::IgnoreHorseStateMessage},
};

struct ItemMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 type;
    s32 area;
    s32 room;
    Vec position;
    f32 radius;

    ItemMessage(s32 source, s32 code, void* payload, s32 id, s32 roomId, const Vec& point, f32 range)
        : sender(source), kind(code), data(payload), item(0), target(id), type(-1), area(-1),
          room(roomId), position(point), radius(range) {}

    virtual ~ItemMessage() {}
};

#ifdef AWL_HOST
typedef Horse RideRecord;
struct LivestockGuideRequest {
    Vec position;
    Vec direction;
    s32 mode;
};
extern "C" void ResetLivestockGuideCounters(LivestockGuide*);
#else
struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    AnimalActor(s32);
    virtual ~AnimalActor();
    virtual s32 MoveTo(s32, Vec*);
    u8 removed;
    u8 hidden;
    u8 disabled;

    Vec* Position() {
        return &position;
    }

    Vec* Direction() {
        return &direction;
    }
};

struct AnimalData : AnimalType {
    AnimalMovement movement;

    u32 Id() const {
        return id;
    }
};

struct AnimalTransform {
    u32 flags;
    f32 offset;
    f32 scale;
    Vec* position;
    Vec* direction;
    u32 field14;

    void SetPose(Vec* point, Vec* heading) {
        position = point;
        direction = heading;
    }

    AnimalTransform() : flags(0), offset(0), scale(0), position(0), direction(0) {}
};

struct AnimalModel {
    virtual void Release();
    virtual void Update();
    virtual bool Visible(const Vec*, const Vec*, const Vec*, const Vec*, f32);
    u8 field04[0x10];
    u32 field14;
    u8 field18[0x3C];
    u8 motion[0x3C];
    AnimalTransform* transform;

    void Bind(AnimalTransform* value) {
        transform = value;
    }

    void SetPose(AnimalTransform* value, Vec* point, Vec* heading) {
        Bind(value);
        value->SetPose(point, heading);
    }
};

struct AnimalView {
    AnimalModel* model;
    Vec position;
    Vec direction;
    f32 speed;
    s32 id;
    AnimalData* data;
};

struct AnimalMotion {
    Vec position;
    Vec velocity;
    Vec offset;
    f32 speed;
    bool active;
    u32 field2C;
    u32 field30;

    AnimalMotion()
        : position(origin), velocity(origin), offset(origin), speed(0.2f), active(true), field2C(0),
          field30(0) {}
};

struct AnimalCollider : MapObjectBase {
    AnimalCollider() : pose(0) {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx, Mtx);
    PositionedActor* pose;
};

struct RideAnimal : AnimalActor, TaskLinks {
    RideAnimal(AnimalData*);
    virtual ~RideAnimal();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
    virtual s32 MoveTo(s32, Vec*);

    void Move();
    void UpdateSlope();
    void Pause();
    void SetState(s32);
    void Command(s32);
    s32 NextState();

    static void operator delete(void*);
    AnimalData* data;
    s32 state;
    AnimalModel* model;
    AnimalTransform transform;
    f32 slope;
    AnimalCollider linked;
    MapObject object;
    s32 item;
    AnimalView* view;
    f32 field1EC;
    f32 speed;
    f32 acceleration;
    Vec velocity;
    AnimalAction action;
    s32 previousState;
    s32 target;
    s32 feedId;
    u8 field220;
    GameTime time;
    u32 field22C;
    AnimalMotion motion;
    f32 jump;
    s32 dialogueStep;
    u8 paused;
    u8 field26D[3];
    LivestockGuide guide;
    Vec destination;
    s32 changePoint;
    u32 timer;
};

struct AnimalSave {
    u8 field00[0x123D0];
    Barn barn;
    u8 field124A4[0x29C78 - 0x123D0 - sizeof(Barn)];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    s32 Room(u32 index) const {
        return rooms[index];
    }

    Vec* Position(u32 index) {
        return &positions[index];
    }

    Vec* Direction(u32 index) {
        return &directions[index];
    }
};
#endif

#ifndef AWL_HOST
typedef AnimalData RideRecord;
#endif

struct RideStateEntry {
    s32 (RideAnimal::*enter)(s32);
    s32 (RideAnimal::*update)();
    s32 (RideAnimal::*tick)();
    s32 (RideAnimal::*end)();
    s32 (RideAnimal::*event)(ItemMessage*);
};

#ifdef AWL_HOST
typedef FieldView RidingCamera;
#else
struct AnimalScene {
    u8 field00[0x5C];
    s32 state;
    u8 field60[8];
    s32 room;

    RoomId Room() const {
        return static_cast<RoomId>(room);
    }
};

struct RidingCamera {
    Vec position;
    u8 field0C[0x10];
    f32 angle;
    u8 field20[0x78];
    u8 active;
};
#endif

inline void CopyPosition(Vec& to, const Vec& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

static const Vec lowerBound = {-1.0f, 0.0f, -1.0f};
static const Vec upperBound = {1.0f, 2.0f, 1.0f};

static const s32 commandStates[5][13] = {
    {3, 4, 1, 1, 1, 3, 0, 1, 1, 1, 55, 55, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {3, 4, 3, 3, 3, 3, 0, 3, 3, 3, 55, 55, 0},
    {3, 4, 3, 3, 3, 3, 0, 3, 3, 3, 55, 55, 0},
    {3, 4, 3, 3, 3, 3, 0, 3, 3, 3, 55, 55, 0},
};

extern "C" {
double atan2(double, double);
double cos(double);
#ifndef AWL_HOST
extern u8* gRuntimeState;
extern void* gAnimalActors;
extern u8* gEventManager;
extern AnimalSave* gSaveGame;
extern void* gResidentManager;
extern AnimalScene* gSceneController;
extern RidingCamera* gFieldView;
#endif
extern const u32 padCopyStatus[];
extern u8 barnActorPool[];
extern RideStateEntry rideActions[];

void UnsetGameTime(GameTime*);
void SetActorPosition(ItemGroup59&, const Vec*);
void DrawActorDisplay(AnimalModel*);
void PlayHorseActionMotion(AnimalModel*, s32, u8);
#ifdef AWL_HOST
Barn* GetEventBarn(void*);
#else
void LoadLivestockModelSlot(AnimalModel*, u32, u32, s32);
void RefreshLivestockModelTextures(AnimalModel*);
AnimalModel* GetAnimalModelSlot(void*, u32);
#endif
void StartFieldCameraYawTransition(RidingCamera*, f32);
void RefreshFieldCameraPlane(RidingCamera*);
void AdjustFieldCameraForTerrain(RidingCamera*);
void UpdateFieldCameraPointPlane(RidingCamera*, Vec*);
#ifndef AWL_HOST
s32 HandleAnimalLifecycleEvent(RideAnimal*, ItemMessage*, u32);
s32 HandleAnimalPlacementEvent(RideAnimal*, ItemMessage*, u32);
#endif
void ResumeRideAnimal(RideAnimal*);
void UpdateSavedHorseStateFlag(const RideAnimal*);
bool IsHorseBeingRidden(RideAnimal*);
u8 ShouldPauseRidingForEvent(RideAnimal*);
u8 ShouldPauseRidingForScene(RideAnimal*);
void UpdateHorseMinuteStats(RideRecord*, u32, s32, Vec*, f32, bool, u32);
void UpdateHorseFeedAtNoon(RideRecord*, s32);
void UpdateHorseAtMidnight(RideRecord*, s32);
#ifndef AWL_HOST
s32 AllocateAnimalActorId(void*, u32);
void ReleaseAnimalActorId(void*, s32);
bool IsActorControlledByEvent(void*, u32);
void SetAnimationEventTrack(AnimalTransform*, s32);
#endif
void FreeRingBufferSlot(void*, void*);
void ClearMotionChildAttachment(void*);
}

inline AnimalActor::AnimalActor(s32 number)
    : PositionedActor(number, 9, 0), removed(0), hidden(0), disabled(0) {
    cosine = cos(3.1415927f);
    rangeSquared = 4.0f;
}

RideAnimal::RideAnimal(RideRecord* record)
    : AnimalActor(AllocateAnimalActorId(gAnimalActors, record->id)), data(record), state(3), model(0),
#ifdef AWL_HOST
      transform(), slope(0), view(gRuntimeState), targetSpeed(0), speed(0), acceleration(0),
      velocity(origin), moving(0), paused(0) {
    s32 index = data->Id();
    ItemGroup59::SetLocation(gSaveGame->rooms[index], &gSaveGame->positions[index]);
    direction = gSaveGame->directions[index];
    model = GetAnimalModelSlot(gResidentManager, index);
    LoadLivestockModelSlot(model, index, data->kind, 2);
    model->playback.effect = &transform;
    transform.position = &position;
    transform.direction = &direction;
    transform.model = model->resources.model;
    SetAnimationEventTrack(&transform, NULL);
    view->field3BC = model;
    view->field3D8 = 0.0f;
    view->field3E0 = data;
    view->start = position;
    view->end = direction;
    view->field3DC = id;
#else
      slope(0), view(&Field<AnimalView>(gRuntimeState, 0x3BC)), field220(0), paused(0) {
    u32 index = data->Id();
    AnimalSave* save = gSaveGame;
    ItemGroup59::SetLocation(save->Room(index), save->Position(index));
    direction = *save->Direction(index);
    model = GetAnimalModelSlot(gResidentManager, index);
    LoadLivestockModelSlot(model, index, data->kind, 2);
    model->Bind(&transform);
    model->SetPose(&transform, Position(), Direction());
    transform.field14 = model->field14;
    SetAnimationEventTrack(&transform, 0);
    view->model = model;
    view->data = data;
    view->position = position;
    view->direction = direction;
    view->id = id;
#endif
    UnsetGameTime(&time);
    linked.ConfigureLarge();
    linked.pose = this;
    linked.Attach();
    SetAnimalMovementObject(&data->movement, &linked);
    SetState(3);
}

inline TaskLinks::~TaskLinks() {}

#include "game/MapObject.inl"

inline void RideAnimal::operator delete(void* ptr) {
    FreeRingBufferSlot(barnActorPool, ptr);
}

RideAnimal::~RideAnimal() {
#ifdef AWL_HOST
    view->field3BC = NULL;
    view->field3D8 = 0.0f;
    view->field3E0 = NULL;
    view->start = origin;
    view->end = origin;
    view->field3DC = 0;
    model->playback.effect = NULL;
    ClearMotionChildAttachment(&model->playback);
    model->Release();
    ReleaseAnimalActorId(gAnimalActors, id);
#else
    Field<AnimalView>(gRuntimeState, 0x3BC).model = 0;
    ClearMotionChildAttachment(model->motion);
    model->Release();
    ReleaseAnimalActorId(gAnimalActors, id);
    view->model = 0;
    view->data = 0;
    view->position = origin;
    view->direction = origin;
    view->id = 0;
#endif
    linked.Detach();
}

s32 RideAnimal::BeginUpdate(u32 events) {
    s32 result;
    u8 shouldRemove = 0;
    if (removed || hidden || disabled) {
        shouldRemove = 1;
    }
    if (shouldRemove) {
        delete this;
        return 1;
    }
    if (ShouldPauseRidingForScene(this) == 1) {
        SetState(20);
    } else if (ShouldPauseRidingForEvent(this) == 1) {
        SetState(21);
    }
    if (events & 0x100) {
        RefreshLivestockModelTextures(model);
    }
    if (events & 0x800) {
        s32 current = state;
        if (current == 0 || static_cast<u32>(current) - 1 <= 7 || IsHorseBeingRidden(this)) {
            if (!paused) {
                Pause();
            }
            paused = 1;
            result = 0;
        } else {
#ifdef AWL_HOST
            if (gSceneController->currentScene != 39) {
#else
            if (gSceneController->state != 39) {
#endif
                (this->*rideActions[state].update)();
            }
            paused = 0;
            result = 0;
        }
    } else {
        if (paused) {
            ResumeRideAnimal(this);
        }
        paused = 0;
        if (events & 4) {
            u32 moving = state == 2 ? 1 : 0;
            s32 currentRoom = room;
            UpdateHorseMinuteStats(data, events, currentRoom, &position, speed, IsHorseBeingRidden(this), moving);
        }
        if (events & 0x20) {
            UpdateHorseFeedAtNoon(data, room);
        }
        if (events & 0x10) {
            UpdateHorseAtMidnight(data, room);
        }
#ifdef AWL_HOST
        if (gSceneController->currentScene != 39) {
#else
        if (gSceneController->state != 39) {
#endif
            (this->*rideActions[state].update)();
        }
        result = 0;
    }
    AnimalSave* save = gSaveGame;
    u32 index = data->id;
    save->rooms[index] = room;
    save->positions[index] = position;
    Vec* directions = save->directions;
    directions[data->id] = direction;
#ifdef AWL_HOST
    view->start = position;
    view->end = direction;
    if (room == gSceneController->currentMode) {
#else
    view->position = position;
    view->direction = direction;
    if (room == gSceneController->Room()) {
#endif
        gTasks->UpdateQueue::Register(this, 0x1000);
    }
    return result;
}

s32 RideAnimal::Tick(u32) {
    if (paused) {
        return 0;
    }
#ifdef AWL_HOST
    if (gSceneController->currentScene == 39) {
#else
    if (gSceneController->state == 39) {
#endif
        return 0;
    }
    (this->*rideActions[state].tick)();
    return 0;
}

s32 RideAnimal::EndUpdate(u32) {
    if (paused) {
        return 0;
    }
#ifdef AWL_HOST
    if (gSceneController->currentScene == 39) {
#else
    if (gSceneController->state == 39) {
#endif
        return 0;
    }
    (this->*rideActions[state].end)();
    return 0;
}

inline bool IsVisible(RideAnimal* self, Vec lower, Vec upper) {
#ifdef AWL_HOST
    return self->model->Update(&self->position, &self->direction, &lower, &upper,
#else
    return self->model->Visible(&self->position, &self->direction, &lower, &upper,
#endif
                                57.29578f * self->slope);
}

s32 RideAnimal::LateUpdate(u32) {
#ifdef AWL_HOST
    if (IsAnimalInEvent(data)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, data->id)) {
#endif
        return 0;
    }
    if (IsVisible(this, lowerBound, upperBound)) {
        gTasks->DrawQueue::Register(this, 0x2001);
    }
    return 0;
}

s32 RideAnimal::Draw(u32) {
    DrawActorDisplay(model);
    return 0;
}

s32 RideAnimal::Receive(ItemMessage* event) {
    s32 result;
#ifdef AWL_HOST
    AnimalMessage* message = reinterpret_cast<AnimalMessage*>(event);
    s32 initial = HandleAnimalLifecycleEvent(this, message, data->id);
#else
    s32 initial = HandleAnimalLifecycleEvent(this, event, data->id);
#endif
    if (initial != 3) {
        return initial;
    }
#ifdef AWL_HOST
    result = HandleAnimalPlacementEvent(this, message, data->id);
#else
    result = HandleAnimalPlacementEvent(this, event, data->id);
#endif
    if (result != 3) {
        if (event->kind == 0x22) {
            SetState(9);
        } else if (IsHorseBeingRidden(this) == 0) {
            ResetAnimalMovement(&data->movement);
            if (state == 0) {
                SetState(0);
            }
        }
        return result;
    }
    return (this->*rideActions[state].event)(event);
}

void RideAnimal::GetTarget(TargetId* out) {
    out->kind = 4;
    out->index = 0;
}

void RideAnimal::Move() {
    Vec next;
    Vec step;
    CopyPosition(step, direction);
    PSVECScale(&step, &step, speed / 30.0f);
#ifdef AWL_HOST
    view->field3D8 = speed;
#else
    view->speed = speed;
#endif
    Vec* current = &position;
    PSVECAdd(current, &step, &next);
    linked.Move(&next, current, &next);
    SetActorPosition(*this, &next);
    UpdateSlope();
    CopyPosition(next, *current);
#ifdef AWL_HOST
    CopyPosition(view->start, next);
    RidingCamera* const camera = gFieldView;
    camera->settings.position = next;
#else
    CopyPosition(view->position, next);
    RidingCamera* const camera = gFieldView;
    camera->position = next;
#endif
    StartFieldCameraYawTransition(camera, 3.1415927f + static_cast<f32>(atan2(direction.x, direction.z)));
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
    if (padCopyStatus[2] & 0x01000000) {
        f32 angle = atan2(-direction.x, -direction.z);
#ifdef AWL_HOST
        camera->SetYaw(angle);
#else
        if (camera->active) {
            camera->angle = angle;
        }
#endif
    }
    UpdateFieldCameraPointPlane(camera, &next);
}

void RideAnimal::UpdateSlope() {
    Vec step = direction;
    Vec front;
    Vec back;
    Vec center;
    front = back = center = position;
    PSVECScale(&step, &step, 0.45f);
    PSVECAdd(&front, &step, &front);
    PSVECSubtract(&back, &step, &back);
    f32 ahead = gMapWorld->OnGround(&front) ? gMapWorld->GroundHeight(&front) : center.y;
    f32 behind = gMapWorld->OnGround(&back) ? gMapWorld->GroundHeight(&back) : center.y;
    slope = atan2(behind - ahead, 1.0);
    center.y = (ahead + behind) / 2.0f;
    SetActorPosition(*this, &center);
}

void RideAnimal::Pause() {
    s32 current = state;
    if (!current) {
        PlayHorseActionMotion(model, 0, data->Sick());
    } else if (static_cast<u32>(current) - 10 <= 1 || current == 12) {
        CopyPosition(velocity, origin);
        SetState(13);
    }
}

extern "C" {
s32 SendActorMessage(ItemMessage*);
s32 ChooseHorseCommandWhileMoving(RideRecord*, const Vec*, const Vec*, s32, u8, u8, s32);
u8 ShouldResumeHorseMovement(RideRecord*);
s32 ChooseRoamingHorseMotion(RideRecord*);
void RollHorseRestDuration(RideRecord*);
void CopyHorseActionPreset(RideRecord*, AnimalAction*, s32);
struct ItemGroups;
extern ItemGroups* gItemGroups;
u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, void*, Vec*, Vec*, s32*, s32, u32, const Vec*, const Vec*,
               f32, f32, f32);
u8 TryTakeBarnFeed(void*, s32*, s32*, s32, s32);

static inline s32 SendTo(RideAnimal* self, s32 code, s32 id) {
    ItemMessage event(self->id, code, NULL, id, 0, origin, 0.0f);
    return SendActorMessage(&event);
}

void ResolveHorseTravelAction(RideAnimal* self) {
    if (!self->data->movement.arrived) {
        s32 motion = ChooseHorseCommandWhileMoving(self->data, &self->position, &self->direction, self->room, 1, 0,
                                 self->id);
        if (motion != 14) {
            self->Command(motion);
            return;
        }
    }

    AnimalSave* save = gSaveGame;
    RideRecord* animal = self->data;
    if (!animal->movement.arrived) {
        s32 mode = animal->movement.mode;
        switch (mode) {
        case 12:
        case 13:
        case 14:
        case 16:
            return;
        }
        if (ShouldResumeHorseMovement(animal)) {
            self->SetState(0);
        } else if (self->data->movement.mode == 20) {
            self->Command(ChooseRoamingHorseMotion(self->data));
        }
        return;
    }

    s32 stall;
    switch (animal->movement.mode) {
    case 12:
        stall = static_cast<s8>(animal->movement.stall);
        goto feed;
    case 13:
#ifdef AWL_HOST
        stall = GetEventBarn(save)->Find(animal->id);
#else
        stall = save->barn.Find(animal->id);
#endif
    feed:
        if (TryTakeBarnFeed(self, &self->feedId, &self->item, self->id, stall)) {
            self->SetState(5);
        } else {
            self->SetState(7);
        }
        return;
    case 14: {
        s32 id;
        s32 group = 4;
        s32 status = 3;
        if (FindNearestActorTarget(gItemGroups, &id, &group, NULL, NULL, NULL, NULL, self->group, 0,
                        &self->position, &self->direction, 0.7853982f, 0.0f, 3.0f)) {
            status = SendTo(self, 21, id);
        }
        if (status == 0) {
            self->item = 3;
            self->SetState(5);
        } else {
            self->SetState(7);
        }
        return;
    }
    case 16:
        RollHorseRestDuration(animal);
        self->SetState(3);
        return;
    case 19:
        CopyHorseActionPreset(animal, &self->action, 1);
        self->SetState(6);
        return;
    case 2:
        CopyHorseActionPreset(animal, &self->action, 2);
        self->SetState(6);
        return;
    case 3:
        self->SetState(7);
        return;
    case 0:
    case 20:
    default:
        self->SetState(3);
        return;
    }
}
}

extern "C" {
void SpawnAnimalMedicineEffect(RideAnimal*, s32, const Vec*, const Vec*);
void ApplyHorseMedicine(RideRecord*, AnimalAction*);
u8 CanHorseReactToShownItem(RideRecord*, s32);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
void SetHorseAnnoyanceReaction(RideRecord*, AnimalAction*, s32);
u8 CanHandFeedHorse(RideRecord*, s32);
u8 ShouldHorseApproachPlayer(RideRecord*, const Vec*, const Vec*);

static inline void SetRequest(RideAnimal* self, LivestockGuideRequest request) {
#ifdef AWL_HOST
    self->guide.position = request.position;
    self->guide.direction = request.direction;
    self->guide.mode = request.mode;
#else
    SetLivestockGuideRequest(&self->guide.request, &request);
#endif
}

s32 HandleHorseInteraction(RideAnimal* self, const ItemMessage* event) {
    s32 previous = self->target;
    self->target = event->sender;
    switch (event->kind) {
    case 6:
        if (self->state == 2 || self->state == 4) {
            self->SetState(27);
        } else {
            self->SetState(24);
        }
        return 0;
    case 19:
        if (self->state == 2 || self->state == 4) {
            self->SetState(45);
        } else {
            self->SetState(30);
        }
        return 0;
    case 17:
        if (self->state == 2 || self->state == 4) {
            self->SetState(45);
        } else {
            self->SetState(32);
        }
        return 0;
    case 1:
        switch (event->item) {
        case 5:
            SpawnAnimalMedicineEffect(self, self->room, &self->position, &self->direction);
            ApplyHorseMedicine(self->data, &self->action);
            self->SetState(22);
            break;
        case 1278:
            if (self->state == 2 || self->state == 4) {
                self->SetState(45);
            } else {
                self->SetState(35);
            }
            break;
        }
        return 0;
    case 4: {
        if (self->state == 2 || self->state == 4 || self->state == 5) {
            return 2;
        }
        self->item = event->item;
        s32 itemId = self->item;
        const ItemInfo* item = itemTable;
        item = &itemTable[itemId];
        if (!(item->flags & 2) && !(item->flags & 4)) {
            if (self->data->Sick()) {
                return 2;
            }
            if (!CanHorseReactToShownItem(self->data, self->item)) {
                return 2;
            }
            self->SetState(37);
            return 0;
        }
        switch (GetAnimalItemReaction(&item, 2)) {
        case 3:
        case 4:
            return 2;
        case 2:
            if (self->data->Sick()) {
                return 2;
            }
            CopyHorseActionPreset(self->data, &self->action, 4);
            self->SetState(47);
            break;
        case 1:
            SetHorseAnnoyanceReaction(self->data, &self->action, 1);
            self->SetState(47);
            break;
        default:
            if (!CanHandFeedHorse(self->data, self->item)) {
                SetHorseAnnoyanceReaction(self->data, &self->action, 1);
                self->SetState(47);
            } else {
                self->SetState(39);
            }
            break;
        }
        return 0;
    }
    case 7:
        self->SetState(41);
        return 0;
    case 9:
        self->SetState(18);
        return 0;
    case 34: {
        Vec* position = &self->position;
        if (ShouldHorseApproachPlayer(self->data, gSaveGame->positions, position)) {
            SetAnimalPresetDestination(&self->data->movement, 16, self->room, position, -1);
            self->SetState(0);
        }
        return 1;
    }
    case 23: {
        const LivestockGuideRequest& request = *static_cast<const LivestockGuideRequest*>(event->data);
        LivestockGuideRequest change = request;
        SetRequest(self, request);
        if (change.mode == 0) {
            self->SetState(50);
            ResetLivestockGuideCounters(&self->guide);
        } else {
            self->SetState(49);
        }
        return 0;
    }
    case 0:
    default:
        self->target = previous;
        return 3;
    }
}

s32 HandleHorseGuideMessage(RideAnimal* self, const ItemMessage* event) {
    if (event->kind == 44) {
        SetRequest(self, *static_cast<const LivestockGuideRequest*>(event->data));
        return 0;
    }
    if (self->previousState == 1) {
        self->SetState(3);
    } else {
        self->SetState(self->previousState);
    }
    return 3;
}

s32 HandleHorseGuideTurnMessage(RideAnimal* self, const ItemMessage* event) {
    if (event->kind == 44) {
        SetRequest(self, *static_cast<const LivestockGuideRequest*>(event->data));
        ResetLivestockGuideCounters(&self->guide);
        return 0;
    }
    return 3;
}
}

void RideAnimal::SetState(s32 next) {
    if (next == 55) {
        return;
    }
    switch (next) {
    case 22:
    case 24:
    case 27:
    case 30:
    case 32:
    case 35:
    case 37:
    case 39:
    case 41:
    case 43:
    case 45:
    case 47:
    case 49:
    case 50:
        previousState = state;
        break;
    }
    state = next;
    UpdateSavedHorseStateFlag(this);
    (this->*rideActions[state].enter)(27);
}

inline s32 CommandState(const RideAnimal* animal, s32 command) {
    return commandStates[animal->state][command];
}

void RideAnimal::Command(s32 command) {
    if (command == 14) {
        return;
    }
    s32 next = CommandState(this, command);
    s32 action;
    switch (command) {
    default:
    case 0:
    case 10:
        action = 0;
        break;
    case 1:
        action = 9;
        break;
    case 2:
        action = 16;
        break;
    case 3:
        action = 18;
        break;
    case 4:
        action = 19;
        break;
    case 5:
        action = 0;
        break;
    case 6:
        action = 1;
        break;
    case 7:
        action = 12;
        break;
    case 8:
        action = 21;
        break;
    case 9:
        action = 11;
        break;
    case 11:
        action = 9;
        break;
    }
    if (next != 55) {
        previousState = state;
        state = next;
        UpdateSavedHorseStateFlag(this);
    }
#ifdef AWL_HOST
    SetAnimationEventTrack(&transform, NULL);
#else
    SetAnimationEventTrack(model->transform, 0);
#endif
    (this->*rideActions[state].enter)(action);
}

s32 RideAnimal::NextState() {
    ++state;
    return (this->*rideActions[state].enter)(27);
}

#ifdef AWL_HOST
s32 RideAnimal::CheckPosition(s32 area, Vec* point) {
#else
s32 RideAnimal::MoveTo(s32 area, Vec* point) {
#endif
    s32 oldRoom;
    Vec* current = &position;
    oldRoom = room;
    ItemGroup59::SetLocation(area, current);
    linked.Move(point, point, point);
    ItemGroup59::SetLocation(oldRoom, current);
    return 1;
}

#ifndef AWL_HOST
inline AnimalActor::~AnimalActor() {}
#endif
