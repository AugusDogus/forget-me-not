#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/Item.h"
#include "game/MapObject.h"
#include "game/MapWorld.h"
#include "game/PackedArray.h"
#include "game/Room.h"
#include "game/VectorMath.h"
#include "game/states/AnimalStates800D0F9C.h"

Vec AnimalStates800D0F9CNorth = axisNorth;
Vec AnimalStates800D0F9CSouth = axisSouth;
Vec AnimalStates800D0F9CWest = axisWest;
Vec AnimalStates800D0F9CEast = axisEast;

typedef AnimalStates800D0F9C Owner;

CommandStateEntry<AnimalStates800D0F9C> animalStates800D0F9CTable[] = {
    {&Owner::EnterCowIdle, &Owner::fn_800CE488, &Owner::TickCowIdle, &Owner::fn_800CE4E4, &Owner::HandleCowInteraction},
    {&Owner::EnterAlternateCowIdle, &Owner::fn_800CE1E4, &Owner::TickAlternateCowIdle, &Owner::fn_800CE240, &Owner::HandleCowInteraction},
    {&Owner::EnterCowNightRest, &Owner::UpdateRestingCowIllness, &Owner::CheckCowWakeTime, &Owner::fn_800CE360, &Owner::HandleCowInteraction},
    {&Owner::EnterCowRest, &Owner::fn_800CE3D4, &Owner::TickCowRest, &Owner::fn_800CE414, &Owner::HandleCowInteraction},
    {&Owner::BeginCowWalk, &Owner::AdvanceCowWalk, &Owner::TickCowWalk, &Owner::fn_800CE0C0, &Owner::HandleCowInteraction},
    {&Owner::PlayCowWalkInterruption, &Owner::fn_800CE124, &Owner::ResumeCowWalkAfterMotion, &Owner::fn_800CE170, &Owner::HandleCowInteraction},
    {&Owner::BeginCowMeal, &Owner::fn_800CE56C, &Owner::fn_800CE570, &Owner::UpdateCowMeal, &Owner::HandleCowInteraction},
    {&Owner::BeginCowFeedSearchFailure, &Owner::fn_800CE750, &Owner::CheckCowFeedSearchMotion, &Owner::fn_800CE798, &Owner::HandleCowInteraction},
    {&Owner::PlayCowMissingFeedReaction, &Owner::fn_800CE7E0, &Owner::FinishCowMissingFeedReaction, &Owner::fn_800CE82C, &Owner::HandleCowInteraction},
    {&Owner::PlayCowArrivalReaction, &Owner::fn_800CE854, &Owner::FinishCowArrivalReaction, &Owner::fn_800CE8A0, &Owner::HandleCowInteraction},
    {&Owner::BeginCowExitCrossing, &Owner::AdvanceCowExitCrossing, &Owner::CompleteCowRoomChange, &Owner::fn_800CEE6C, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginGuidedCowExitApproach, &Owner::AdvanceGuidedCowExitApproach, &Owner::CheckGuidedCowExitArrival, &Owner::fn_800CEA0C, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginCowExitCrossing, &Owner::AdvanceCowExitCrossing, &Owner::CompleteCowRoomChange, &Owner::fn_800CEE6C, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginCowMilkingQueueWalk, &Owner::AdvanceCowMilkingRoute, &Owner::CheckCowMilkingQueueArrival, &Owner::fn_800CF00C, &Owner::HandleCowInteraction},
    {&Owner::EnterCowMilkingQueueIdle, &Owner::fn_800CF33C, &Owner::fn_800CF340, &Owner::fn_800CF344, &Owner::HandleCowInteraction},
    {&Owner::BeginCowMilkingReturnWalk, &Owner::AdvanceCowMilkingRoute, &Owner::FinishCowMilkingReturnWalk, &Owner::fn_800CF00C, &Owner::HandleCowInteraction},
    {&Owner::fn_800CF348, &Owner::fn_800CF34C, &Owner::fn_800CF350, &Owner::fn_800CF354, &Owner::AdvanceCowCareOnCue},
    {&Owner::PlayCowMedicineReaction, &Owner::fn_800CF37C, &Owner::ResumeCowAfterMedicine, &Owner::fn_800CF3A4, &Owner::IgnoreBusyCowEvent},
    {&Owner::ResetCowStatusMessageStage, &Owner::fn_800CF3B4, &Owner::fn_800CF3B8, &Owner::fn_800CF3BC, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::OpenNextCowStatusMessage, &Owner::fn_800CF444, &Owner::AdvanceCowStatusDialogue, &Owner::fn_800CF53C, &Owner::IgnoreBusyCowEvent},
    {&Owner::PlayCowTalkReaction, &Owner::fn_800CF58C, &Owner::FinishCowTalkReaction, &Owner::fn_800CF5D8, &Owner::IgnoreBusyCowEvent},
    {&Owner::ResetCowStatusMessageStage, &Owner::fn_800CF3B4, &Owner::fn_800CF3B8, &Owner::fn_800CF3BC, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::OpenNextCowStatusMessage, &Owner::fn_800CF444, &Owner::AdvanceCowStatusDialogue, &Owner::fn_800CF53C, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CF5DC, &Owner::fn_800CF5E0, &Owner::ResumeRestingCowAfterTalk, &Owner::fn_800CF608, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CF60C, &Owner::fn_800CF610, &Owner::fn_800CF614, &Owner::fn_800CF618, &Owner::AdvanceCowCareOnCue},
    {&Owner::BeginCowPettingReaction, &Owner::fn_800CF668, &Owner::FinishCowPettingReaction, &Owner::fn_800CF6B4, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CF6B8, &Owner::fn_800CF6BC, &Owner::fn_800CF6C0, &Owner::fn_800CF6C4, &Owner::AdvanceCowCareOnCue},
    {&Owner::BeginCowWashReaction, &Owner::fn_800CF75C, &Owner::FinishCowWashReaction, &Owner::fn_800CF7A8, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CF7AC, &Owner::fn_800CF7B0, &Owner::fn_800CF7B4, &Owner::fn_800CF7B8, &Owner::AdvanceCowCareOnCue},
    {&Owner::BeginCowBrushReaction, &Owner::fn_800CF7FC, &Owner::FinishCowBrushReaction, &Owner::fn_800CF848, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginCowMilking, &Owner::fn_800CF870, &Owner::fn_800CF874, &Owner::fn_800CF878, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::PlayCowMilkingMotion, &Owner::fn_800CF8D8, &Owner::fn_800CF8DC, &Owner::SendCowMilkProduct, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CF9FC, &Owner::fn_800CFA00, &Owner::fn_800CFA04, &Owner::fn_800CFA08, &Owner::EndCowMilkingOnCue},
    {&Owner::fn_800CFA0C, &Owner::fn_800CFA10, &Owner::fn_800CFA14, &Owner::fn_800CFA18, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::OpenCowCalvingDialogue, &Owner::fn_800CFA88, &Owner::FinishCowCalvingDialogue, &Owner::fn_800CFB8C, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFB90, &Owner::fn_800CFB94, &Owner::ResumeCowAfterCalvingDialogue, &Owner::fn_800CFBBC, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFBC0, &Owner::fn_800CFBC4, &Owner::fn_800CFBC8, &Owner::fn_800CFBCC, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::BeginCowItemReaction, &Owner::fn_800CFC14, &Owner::fn_800CFC18, &Owner::FinishCowItemReaction, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFCE0, &Owner::fn_800CFCE4, &Owner::fn_800CFCE8, &Owner::fn_800CFCEC, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::BeginCowHandFeeding, &Owner::fn_800CFD58, &Owner::fn_800CFD5C, &Owner::FinishCowHandFeeding, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFE9C, &Owner::fn_800CFEA0, &Owner::fn_800CFEA4, &Owner::fn_800CFEA8, &Owner::AdvanceCowCareOnCue},
    {&Owner::BeginCowAnnoyanceReaction, &Owner::fn_800CFEEC, &Owner::FinishCowAnnoyanceReaction, &Owner::fn_800CFF38, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFF3C, &Owner::fn_800CFF40, &Owner::fn_800CFF44, &Owner::fn_800CFF48, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::PlayStoredCowResponse, &Owner::fn_800CFF70, &Owner::fn_800CFF74, &Owner::FinishStoredCowResponse, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800D003C, &Owner::fn_800D0040, &Owner::fn_800D0044, &Owner::fn_800D0048, &Owner::AdvanceCowCareOnCue},
    {&Owner::PlayCowCareResponse, &Owner::fn_800D0070, &Owner::FinishCowCareResponse, &Owner::fn_800D00BC, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginGuidedCowMovement, &Owner::UpdateGuidedCowMovement, &Owner::fn_800D01A8, &Owner::TryStartGuidedCowExit, &Owner::HandleCowGuideEvent},
    {&Owner::BeginCowGuideTurnDelay, &Owner::TickCowGuideTurnDelay, &Owner::CheckCowGuideTurnDelay, &Owner::fn_800D0308, &Owner::HandleCowGuideEvent},
    {&Owner::BeginGuidedCowTurn, &Owner::UpdateGuidedCowTurn, &Owner::CheckCowGuideTurnTimeout, &Owner::fn_800D0404, &Owner::HandleCowGuideTurnEvent},
    {&Owner::fn_800CFBC0, &Owner::fn_800CFBC4, &Owner::fn_800CFBC8, &Owner::fn_800CFBCC, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::BeginCalfOfferApproach, &Owner::AdvanceCowWalk, &Owner::AdvanceCalfOfferOnArrival, &Owner::fn_800D04F4, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginCowItemReaction, &Owner::fn_800CFC14, &Owner::fn_800CFC18, &Owner::FinishCowItemReaction, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFCE0, &Owner::fn_800CFCE4, &Owner::fn_800CFCE8, &Owner::fn_800CFCEC, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::BeginCalfOfferApproach, &Owner::AdvanceCowWalk, &Owner::AdvanceCalfOfferOnArrival, &Owner::fn_800D04F4, &Owner::IgnoreBusyCowEvent},
    {&Owner::BeginCowHandFeeding, &Owner::fn_800CFD58, &Owner::fn_800CFD5C, &Owner::FinishCowHandFeeding, &Owner::IgnoreBusyCowEvent},
    {&Owner::fn_800CFF3C, &Owner::fn_800CFF40, &Owner::fn_800CFF44, &Owner::fn_800CFF48, &Owner::AdvanceCowInteractionOnCue},
    {&Owner::BeginCalfOfferApproach, &Owner::AdvanceCowWalk, &Owner::AdvanceCalfOfferOnArrival, &Owner::fn_800D04F4, &Owner::IgnoreBusyCowEvent},
    {&Owner::PlayStoredCowResponse, &Owner::fn_800CFF70, &Owner::fn_800CFF74, &Owner::FinishStoredCowResponse, &Owner::IgnoreBusyCowEvent},
};

#include "game/AnimalMovement.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/LivestockRecord.h"
#include "game/ResidentSlots.h"
#include "game/SaveGame.h"
typedef Livestock LivestockData;

struct GuideRequest {
    Vec position;
    Vec direction;
    s32 mode;
};

struct LivestockActor : AnimalControllerLinks, TaskLinks {
    LivestockData* data;
    s32 state;
    AnimalDisplay* model;
#else
struct LivestockRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;

    virtual u8 Sick() const = 0;
    virtual u8 Type() const = 0;
};

struct LivestockData : LivestockRecord {
    AnimalMovement movement;
    u8 data6C[0x170 - 0x6C];
    bool fed;
    u8 data171[5];
    bool moved;
};

struct LivestockIdentity {
    u8 data00[4];
    s32 id;
    s32 kind;
    s32 group;
};

struct LivestockGuide {
    Vec position;
    Vec direction;
    s32 mode;
};

struct LivestockAction {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};

struct LivestockActor {
    u8 data00[0x14];
    LivestockIdentity* identity;
    u8 data18[0x18];
    u8 location[0x1C];
    Vec position;
    Vec direction;
    s32 room;
    u8 data68[0x68];
    LivestockData* data;
    s32 state;
    u8* model;
#endif
    LinkedMapObject collision;
    s32 previous;
    s32 recipient;
    s32 feedTarget;
    s32 item;
    LivestockAction action;
    s32 result;
    LivestockGuide guide;
#ifndef AWL_HOST
    u8 data154[8];
#endif
    s32 timer;
    Vec heading;
    s32 exit;
    bool paused;
#ifdef AWL_HOST
    Cast::Path route;
#else
    u8 data171[3];
    u8 route[0x70];
#endif

    s32 SendTo(s32 code, s32 id);
};

#ifdef AWL_HOST
static inline void SetLivestockGuideRequest(LivestockGuide* guide, const GuideRequest& request) {
    guide->position = request.position;
    guide->direction = request.direction;
    guide->mode = request.mode;
}

static inline s32 CowId(const LivestockActor* self) { return self->id; }
static inline s32& CowGroup(LivestockActor* self) { return self->group; }
static inline ItemGroup59* CowLocation(LivestockActor* self) { return self; }
#else
typedef LivestockGuide GuideRequest;
#define CowId(self) (self)->identity->id
#define CowGroup(self) ((self)->identity->group)
#define CowLocation(self) (self)->location
#endif

struct LivestockEvent {
    s32 sender;
    s32 type;
    const void* parameter;
    s32 state;
    s32 recipient;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    LivestockEvent(s32 actor, s32 kind, s32 receiver, const void* data = NULL)
        : sender(actor), type(kind), parameter(data), state(0), recipient(receiver), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~LivestockEvent() {}
};

struct AnimalProduct {
    s32 kind;
    u32 quantity;
};

struct ItemGroups;

extern "C" {
extern ItemGroups* gItemGroups;
extern void* gEventManager;
extern void* gDialogTask;
#ifdef AWL_HOST
Barn* GetEventBarn(SaveGame*);
bool IsDialogueWindowActive();
#else
extern u8* gSaveGame;
#endif

void EnqueueLivestock(void*, s32, s32);
u32 GetRemainingMapMilkCapacity(void*);
u8 IsCalfKind(s32);
void SetActorPosition(void*, const Vec*);
void SetActorLocation(void*, s32, const Vec*);
u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, void*, Vec*, Vec*, s32*, s32, u32, const Vec*, const Vec*,
               f32, f32, f32);
s32 SendActorMessage(const LivestockEvent&);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
u8 IsMilkItem(s32, u8);
#ifdef AWL_HOST
u8 FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, u8, s32, s32, s32, Vec, f32, f32, f32);
#else
void FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, f32, f32, f32, Vec);
#endif
void QueueLivestockPalette(s32, s32, u8, s32, u8);
void LoadPendingLivestockPalettes();
f32 GetLivestockModelScale(s32);
void PlayCowActionMotionAtSpeed(void*, s32, s32, u8, f32);
void SetLivestockModelTextureFrame(void*, s32, s32);
void RefreshLivestockModelTextures(void*);
#ifndef AWL_HOST
void SetLivestockGuideRequest(LivestockGuide*, LivestockGuide);
#endif
void AdvanceLivestockGuide(LivestockGuide*, MapObjectBase*, Vec*, Vec*, const Vec*, const Vec*);
u8 FindLivestockGuideExit(LivestockGuide*, u8, s32*, Vec*, Vec*, const Vec*, const Vec*, s32*);
void ResetLivestockGuideCounters(LivestockGuide*);
void TurnLivestockGuide(LivestockGuide*, Vec*, const Vec*);
void SpawnAnimalMedicineEffect(LivestockActor*, s32, const Vec*, const Vec*);
u8 TryTakeBarnFeed(void*, s32*, s32*, s32, s32);
void SetLargeAnimalState(LivestockActor*, s32);
void DispatchLargeAnimalCommand(LivestockActor*, s32);
void AdvanceLargeAnimalState(LivestockActor*);
void PlayLargeAnimalAction(LivestockActor*, const LivestockAction*);
u8 CanGuideLargeAnimal(const LivestockActor*);
void WashLivestock(LivestockData*, LivestockAction*);
void TreatLivestockIllness(LivestockData*, LivestockAction*);
s32 GetCowMilkItem(LivestockData*);
u32 GetCowMilkQuantity(LivestockData*);
void ApplyLivestockAnnoyanceReaction(LivestockData*, LivestockAction*, s32);
u8 HasLivestockItemReaction(LivestockData*, s32);
void PlanCowMovement(LivestockData*, Vec*, Vec*, s32, s32, s32);
void UpdateCowMovementTargets(LivestockData*, Vec*, Vec*, s32, s32, s32);
u8 ShouldUseCowCalvingModel(LivestockData*);
u8 IsCowMilkingWindowOpen(LivestockData*);
void SetCowResponseFromTable(LivestockData*, LivestockAction*, s32);
s32 ChooseWalkingCowActivity(LivestockData*);
u8 IsCowStaminaLow(LivestockData*);
u8 IsCalfOldEnoughForFodder(LivestockData*);
s32 HandleCowMilkingRequest(LivestockActor*, const LivestockEvent*);
s32 HandleCalfItemOffer(LivestockActor*, const LivestockEvent*);
void TryStartEventById(void*, s32, s32, s32);
void AdvanceWaypointPath(void*, s32);
u8 IsWaypointPathFinished(void*);
const Vec* GetWaypointPathPosition(void*);
const Vec* GetWaypointPathHeading(void*);
f32 GetWaypointPathSpeed(void*);
u8 IsCurrentMotionFinished(void*);

void BeginCowWalk(LivestockActor* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
    s32 kind = self->data->kind;
    f32 speed = self->data->movement.speed;
    f32 rate = 30.0f * speed / (1.5f * GetLivestockModelScale(kind));
    PlayCowActionMotionAtSpeed(self->model, kind, 1, self->data->Sick(), rate);
    PlanCowMovement(self->data, &self->position, &self->direction, self->room, 1, CowId(self));
}

void AdvanceCowWalk(LivestockActor* self) {
    if (!AdvanceAnimalMovement(&self->data->movement, true)) {
        CopyVector(&self->direction, &self->data->movement.direction);
        return;
    }
    Vec position = self->data->movement.position;
    SetActorPosition(CowLocation(self), &position);
    CopyVector(&self->direction, &self->data->movement.direction);
}
}

inline s32 LivestockActor::SendTo(s32 code, s32 id) {
#ifdef AWL_HOST
    return SendActorMessage(LivestockEvent(this->id, code, id));
#else
    return SendActorMessage(LivestockEvent(identity->id, code, id));
#endif
}

extern "C" {
void TickCowWalk(LivestockActor* self) {
    if (!self->data->movement.arrived && self->data->movement.mode != 21) {
        UpdateCowMovementTargets(self->data, &self->position, &self->direction, self->room, 1, CowId(self));
    }

#ifdef AWL_HOST
    SaveGame* save;
#else
    u8* save;
#endif
    LivestockData* cow = self->data;
    if (!cow->movement.arrived) {
        switch (cow->movement.mode) {
        case 4:
        case 7:
        case 12:
        case 13:
        case 14:
            break;
        default:
            DispatchLargeAnimalCommand(self, ChooseWalkingCowActivity(cow));
            break;
        }
        return;
    }

    save = gSaveGame;
    s32 stall;
    switch (cow->movement.mode) {
    case 2:
        SetCowResponseFromTable(cow, &self->action, 2);
        SetLargeAnimalState(self, 9);
        break;
    case 3:
        SetLargeAnimalState(self, 7);
        break;
    case 4:
        self->exit = 6;
        CopyVector(&self->heading, &axisNorth);
        SetLargeAnimalState(self, 10);
        break;
    case 6:
#ifdef AWL_HOST
        if (save->calfFeedPending) {
            self->item = 3;
            save->calfFeedPending = false;
#else
        if (save[0x299B0]) {
            self->item = 3;
            save[0x299B0] = 0;
#endif
            SetLargeAnimalState(self, 6);
        } else {
            SetLargeAnimalState(self, 7);
        }
        break;
    case 12:
        stall = s8(cow->movement.stall);
        goto feed;
    case 13:
#ifdef AWL_HOST
        stall = GetEventBarn(save)->Find(cow->id);
#else
        stall = Field<Barn>(save, 0x123D0).Find(cow->id);
#endif
    feed:
        if (TryTakeBarnFeed(self, &self->feedTarget, &self->item, CowId(self), stall)) {
            SetLargeAnimalState(self, 6);
            break;
        }
        SetLargeAnimalState(self, 7);
        break;
    case 14: {
        s32 id;
        s32 group = 4;
        s32 status = 3;
        if (FindNearestActorTarget(gItemGroups, &id, &group, NULL, NULL, NULL, NULL, CowGroup(self), 0,
                        &self->position, &self->direction, 0.7853982f, 0.0f, 3.0f)) {
            status = self->SendTo(21, id);
        }
        if (status == 0) {
            self->item = 3;
            SetLargeAnimalState(self, 6);
        } else {
            SetLargeAnimalState(self, 7);
        }
        break;
    }
    case 19:
        SetCowResponseFromTable(cow, &self->action, 3);
        SetLargeAnimalState(self, 9);
        break;
    case 17:
        SetCowResponseFromTable(cow, &self->action, 1);
        SetLargeAnimalState(self, 9);
        break;
    case 0:
    case 21:
    default:
        SetLargeAnimalState(self, 0);
        break;
    }
    ResetAnimalMovement(&self->data->movement);
}

void UpdateCowMeal(LivestockActor* self) {
    if (self->timer % 10 == 0) {
        self->SendTo(28, self->feedTarget);
    }
    ++self->timer;
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (IsCurrentMotionFinished(self->model + 0x54)) {
#endif
        self->SendTo(27, self->feedTarget);
        SetLargeAnimalState(self, 0);
    }
}

void BeginGuidedCowExitApproach(LivestockActor* self) {
    s32 source = CowId(self);
    LivestockEvent event(source, 46, MapChangePoint(self->exit).ObjectId());
    SendActorMessage(event);
}

static inline void SignalExit(LivestockActor* animal, s32 type) {
    s32 id = CowId(animal);
    SendActorMessage(LivestockEvent(id, type, MapChangePoint(animal->exit).ObjectId()));
}

void BeginCowExitCrossing(LivestockActor* animal) {
    Vec target;
    PSVECScale(&animal->heading, &target, 2.0f);
    const Vec* current = &animal->position;
    PSVECAdd(current, &target, &target);
    SetAnimalPointTarget(&animal->data->movement, &target, animal->room, current);
    SignalExit(animal, 46);
}

void CompleteCowRoomChange(LivestockActor* animal) {
    if (!animal->data->movement.arrived) {
        return;
    }
    s32 previousRoom = animal->room;
    MapChangePoint exit(animal->exit);
    Vec position = exit.record->position;
    s32 room = exit.Room();
    position.y = gMapWorld->RoomHeight(room, &position);
    SetActorLocation(CowLocation(animal), room, &position);
    animal->direction = exit.record->direction;
    s32 id = CowId(animal);
    SendActorMessage(LivestockEvent(id, 47, exit.ObjectId()));
    id = CowId(animal);
    SendActorMessage(LivestockEvent(id, 27, exit.ObjectId()));
    Vec target = position;
    if (animal->exit != 6 && animal->exit != 48) {
#ifdef AWL_HOST
        FindNearbyMapPlacement(gMapWorld, &target, animal->room, position, 10, 2, 4, 0, unitZ,
                               2.0f, 10.0f, 1.0f);
#else
        FindNearbyMapPlacement(gMapWorld, &target, animal->room, position, 10, 2, 4, 0, 2.0f, 10.0f, 1.0f,
                    unitZ);
#endif
    }
    target.y = gMapWorld->RoomHeight(room, &target);
    SetActorPosition(CowLocation(animal), &target);
    ResetAnimalMovement(&animal->data->movement);
    if (animal->exit == 6 || animal->exit == 48) {
#ifdef AWL_HOST
        gSaveGame->queue.Enqueue(animal->data->id, previousRoom);
#else
        EnqueueLivestock(&Field<u8>(gSaveGame, 0x118F4), animal->data->id, previousRoom);
#endif
        SetLargeAnimalState(animal, 14);
        animal->data->moved = true;
    } else {
        SetLargeAnimalState(animal, 0);
    }
}

static inline void PlayRoute(LivestockActor* animal) {
    s32 kind = animal->data->kind;
    f32 stride = 1.5f * GetLivestockModelScale(kind);
    f32 speed = 30.0f * GetWaypointPathSpeed(&animal->route) / stride;
    PlayCowActionMotionAtSpeed(animal->model, kind, 1, animal->data->Sick(), speed);
}

void BeginCowMilkingQueueWalk(LivestockActor* animal) {
    PlayRoute(animal);
}

void AdvanceCowMilkingRoute(LivestockActor* animal) {
    AdvanceWaypointPath(&animal->route, 1);
    Vec position = *GetWaypointPathPosition(&animal->route);
    if (animal->room == 1) {
        position.y = gMapWorld->GroundHeight(&position);
    } else {
        position.y = 0.0f;
    }
    SetActorPosition(CowLocation(animal), &position);
    animal->direction = *GetWaypointPathHeading(&animal->route);
}

void BeginCowMilkingReturnWalk(LivestockActor* animal) {
    PlayRoute(animal);
    switch (animal->room) {
    case 1:
    default:
        animal->exit = 6;
        break;
    case 7:
        animal->exit = 48;
        break;
    }
    SignalExit(animal, 46);
}

void FinishCowMilkingReturnWalk(LivestockActor* animal) {
    if (!IsWaypointPathFinished(&animal->route)) {
        return;
    }
    SignalExit(animal, 47);
    SignalExit(animal, 27);
    SetLargeAnimalState(animal, 0);
    Vec position;
    const Vec* current = &animal->position;
    animal->collision.Move(&position, current, current);
    SetActorPosition(CowLocation(animal), &position);
}

static inline void NotifyOwner(LivestockActor* animal, s32 type, const void* parameter = NULL) {
    s32 recipient = animal->recipient;
    SendActorMessage(LivestockEvent(CowId(animal), type, recipient, parameter));
}

void AdvanceCowStatusDialogue(LivestockActor* animal) {
#ifdef AWL_HOST
    if (IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) != 0) {
#endif
        return;
    }
    if (animal->result >= 0) {
        SetLargeAnimalState(animal, 19);
        return;
    }
    NotifyOwner(animal, 28);
    AdvanceLargeAnimalState(animal);
    if (animal->result == -2) {
        TryStartEventById(gEventManager, 333, 0, 0);
    }
}

static inline void RefreshAnimal(LivestockActor* animal, s32 kind, s32 id, u8 status) {
#ifdef AWL_HOST
    QueueLivestockPalette(id - 49, kind, animal->data->State(), 2, status);
#else
    QueueLivestockPalette(id - 49, kind, animal->data->Type(), 2, status);
#endif
}

void BeginCowWashReaction(LivestockActor* animal) {
    LivestockAction action;
    WashLivestock(animal->data, &action);
    PlayLargeAnimalAction(animal, &action);
    s32 kind = animal->data->kind;
    s32 id = animal->data->id;
    RefreshAnimal(animal, kind, id, ShouldUseCowCalvingModel(animal->data));
    LoadPendingLivestockPalettes();
    RefreshLivestockModelTextures(animal->model);
}

static inline bool AnimationDone(LivestockActor* animal) {
#ifdef AWL_HOST
    return IsCurrentMotionFinished(&animal->model->playback) != 0;
#else
    return IsCurrentMotionFinished(&Field<u8>(animal->model, 0x54)) != 0;
#endif
}

void SendCowMilkProduct(LivestockActor* animal) {
    if (!AnimationDone(animal)) {
        return;
    }
#ifdef AWL_HOST
    u32 capacity = GetRemainingMapMilkCapacity(&gSaveGame->mapItems);
#else
    u32 capacity = GetRemainingMapMilkCapacity(&Field<u8>(gSaveGame, 0x27E58));
#endif
    AnimalProduct product;
    product.kind = GetCowMilkItem(animal->data);
    if (product.kind == 6) {
        product.quantity = 1;
    } else {
        product.quantity = GetCowMilkQuantity(animal->data);
    }
    if (product.quantity > capacity) {
        product.quantity = capacity;
    }
    NotifyOwner(animal, 28, &product);
    AdvanceLargeAnimalState(animal);
}

static inline u8 SavedFlag() {
#ifdef AWL_HOST
    return gSaveGame->eventFlags.active.Test(304);
#else
    return Field<PackedArray>(gSaveGame, 0x1213C).Get(304) ? 1 : 0;
#endif
}

void FinishCowCalvingDialogue(LivestockActor* animal) {
#ifdef AWL_HOST
    if (IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) != 0) {
#endif
        return;
    }
    NotifyOwner(animal, 28);
    AdvanceLargeAnimalState(animal);
    if (animal->result == -1 && SavedFlag()) {
        TryStartEventById(gEventManager, 333, 0, 0);
    }
}

void FinishCowItemReaction(LivestockActor* animal) {
    if (AnimationDone(animal)) {
        NotifyOwner(animal, 28);
        SetLargeAnimalState(animal, animal->previous);
    }
}

void FinishCowHandFeeding(LivestockActor* animal) {
    if (AnimationDone(animal)) {
        NotifyOwner(animal, 28);
        NotifyOwner(animal, 30);
        SetLargeAnimalState(animal, animal->previous);
    }
}

void FinishStoredCowResponse(LivestockActor* animal) {
    if (AnimationDone(animal)) {
        NotifyOwner(animal, 28);
        SetLargeAnimalState(animal, animal->previous);
    }
}

void UpdateGuidedCowMovement(LivestockActor* animal) {
    Vec position, direction;
    AdvanceLivestockGuide(&animal->guide, &animal->collision, &position, &direction, &animal->position,
                &animal->direction);
    SetActorPosition(CowLocation(animal), &position);
    animal->direction = direction;
}

void TryStartGuidedCowExit(LivestockActor* animal) {
    Vec position, direction;
    const Vec* current;
    if (FindLivestockGuideExit(&animal->guide, IsCowMilkingWindowOpen(animal->data), &animal->exit, &position, &direction,
                    (current = &animal->position), &animal->direction, &CowGroup(animal))) {
        SetAnimalPointTarget(&animal->data->movement, &position, animal->room, current);
        animal->heading = direction;
        SetLargeAnimalState(animal, 11);
    }
}

void UpdateGuidedCowTurn(LivestockActor* animal) {
    Vec direction;
    TurnLivestockGuide(&animal->guide, &direction, &animal->direction);
    animal->direction = direction;
}

void BeginCalfOfferApproach(LivestockActor* animal) {
    s32 kind = animal->data->kind;
    f32 speed = animal->data->movement.speed;
    f32 rate = 30.0f * speed / (1.5f * GetLivestockModelScale(kind));
    PlayCowActionMotionAtSpeed(animal->model, kind, 1, animal->data->Sick(), rate);
    ResetAnimalMovement(&animal->data->movement);
    SetAnimalPresetDestination(&animal->data->movement, 7, animal->room, &animal->position, -1);
}

s32 HandleCowGuideEvent(LivestockActor* animal, const LivestockEvent* event) {
    if (event->type == 44) {
        SetLivestockGuideRequest(&animal->guide, *static_cast<const GuideRequest*>(event->parameter));
        return 0;
    }
    SetLargeAnimalState(animal, animal->previous);
    return 3;
}

s32 HandleCowGuideTurnEvent(LivestockActor* animal, const LivestockEvent* event) {
    if (event->type == 44) {
        SetLivestockGuideRequest(&animal->guide, *static_cast<const GuideRequest*>(event->parameter));
        ResetLivestockGuideCounters(&animal->guide);
        return 0;
    }
    return 3;
}

static inline GuideRequest Guide(const LivestockEvent* event) {
    GuideRequest guide = *static_cast<const GuideRequest*>(event->parameter);
    return guide;
}

s32 HandleCowInteraction(LivestockActor* animal, const LivestockEvent* event) {
    s32 previous = animal->recipient;
    animal->recipient = event->sender;
    switch (event->type) {
    case 6:
        animal->previous = animal->state;
        if (animal->state == 2 || animal->state == 3) {
            SetLargeAnimalState(animal, 21);
        } else {
            SetLargeAnimalState(animal, 18);
        }
        return 0;
    case 19:
        if (animal->state == 2 || animal->state == 3) {
            SetLargeAnimalState(animal, 40);
        } else if (animal->state == 6) {
            SetCowResponseFromTable(animal->data, &animal->action, 6);
            SetLargeAnimalState(animal, 44);
        } else {
            SetLargeAnimalState(animal, 24);
        }
        return 0;
    case 17:
        if (animal->state == 2) {
            SetLargeAnimalState(animal, 40);
        } else if (animal->data->Sick()) {
            ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 2);
            SetLargeAnimalState(animal, 44);
        } else {
            switch (animal->state) {
            case 3:
                SetLargeAnimalState(animal, 40);
                break;
            case 0:
            case 1:
            case 6:
                SetLargeAnimalState(animal, 26);
                break;
            case 4:
                SetLargeAnimalState(animal, 26);
                break;
            default:
                return 2;
            }
        }
        return 0;
    case 1:
        switch (event->state) {
        case 5:
            SpawnAnimalMedicineEffect(animal, animal->room, &animal->position, &animal->direction);
            TreatLivestockIllness(animal->data, &animal->action);
            SetLargeAnimalState(animal, 16);
            break;
        case 1278:
            if (animal->state == 2) {
                SetLargeAnimalState(animal, 40);
            } else if (animal->data->Sick()) {
                SetLargeAnimalState(animal, 28);
            } else {
                switch (animal->state) {
                case 3:
                    SetLargeAnimalState(animal, 40);
                    break;
                case 0:
                case 1:
                case 6:
                    SetLargeAnimalState(animal, 28);
                    break;
                case 4:
                    SetLargeAnimalState(animal, 28);
                    break;
                default:
                    return 2;
                }
            }
            break;
        case 1270:
        case 1271:
            return HandleCowMilkingRequest(animal, event);
        }
        return 0;
    case 4: {
        if (animal->state == 2 || animal->state == 3 || animal->state == 6) {
            return 2;
        }
        animal->item = event->state;
        s32 id = animal->item;
        const ItemInfo* item = itemTable;
        item += id;
        if (IsCalfKind(animal->data->kind)) {
            return HandleCalfItemOffer(animal, event);
        }
        if (!(item->flags & 2) && !(item->flags & 4)) {
            if (animal->data->Sick()) {
                return 2;
            }
            if (!HasLivestockItemReaction(animal->data, animal->item)) {
                return 2;
            }
            SetLargeAnimalState(animal, 36);
            return 0;
        }
        switch (GetAnimalItemReaction(&item, 0)) {
        case 3:
        case 4:
            return 2;
        case 2:
            if (animal->data->Sick()) {
                return 2;
            }
            SetCowResponseFromTable(animal->data, &animal->action, 5);
            SetLargeAnimalState(animal, 42);
            break;
        case 1:
            ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 1);
            SetLargeAnimalState(animal, 42);
            break;
        default:
            if (animal->item == 3) {
                if (!animal->data->fed) {
                    SetLargeAnimalState(animal, 38);
                } else {
                    ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 1);
                    SetLargeAnimalState(animal, 42);
                }
            } else if (IsCowStaminaLow(animal->data)) {
                SetLargeAnimalState(animal, 38);
            } else {
                ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 1);
                SetLargeAnimalState(animal, 42);
            }
            break;
        }
        return 0;
    }
    case 22:
        return HandleCowMilkingRequest(animal, event);
    case 23: {
        if (!CanGuideLargeAnimal(animal)) {
            return 3;
        }
        const GuideRequest& request = Guide(event);
        SetLivestockGuideRequest(&animal->guide, request);
        if (request.mode == 0) {
            SetLargeAnimalState(animal, 47);
            ResetLivestockGuideCounters(&animal->guide);
        } else {
            SetLargeAnimalState(animal, 46);
        }
        return 0;
    }
    default:
        animal->recipient = previous;
        return 3;
    }
}

s32 HandleCalfItemOffer(LivestockActor* animal, const LivestockEvent*) {
    s32 id = animal->item;
    const ItemInfo* item = itemTable;
    item += id;
    if (animal->data->Sick()) {
        return 2;
    }
    if (animal->item == 3) {
        if (!animal->data->fed && IsCalfOldEnoughForFodder(animal->data)) {
            SetLargeAnimalState(animal, 52);
        } else {
            ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 1);
            SetLargeAnimalState(animal, 55);
        }
        return 0;
    }
    if (IsMilkItem(animal->item, 1)) {
        if (!animal->data->fed) {
            SetLargeAnimalState(animal, 52);
        } else {
            ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 1);
            SetLargeAnimalState(animal, 55);
        }
        return 0;
    }
    switch (GetAnimalItemReaction(&item, 1)) {
    case 3:
    case 4:
        return 2;
    case 1:
        ApplyLivestockAnnoyanceReaction(animal->data, &animal->action, 1);
        SetLargeAnimalState(animal, 42);
        return 0;
    case 0:
    case 2:
    default:
        SetCowResponseFromTable(animal->data, &animal->action, 5);
        SetLargeAnimalState(animal, 42);
        return 0;
    }
}
}
