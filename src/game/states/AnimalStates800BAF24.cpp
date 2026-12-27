#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/FieldEvent.h"
#include "game/ResidentSlots.h"
#else
#include "game/AnimalAction.h"
#endif
#include "game/AnimalMovement.h"
#include "game/ActorSpeed.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/MapObject.h"
#include "game/MapWorld.h"
#include "game/Room.h"
#include "game/Virtual.h"
#include "game/states/AnimalStates800BAF24.h"

Vec AnimalStates800BAF24North = axisNorth;
Vec AnimalStates800BAF24South = axisSouth;
Vec AnimalStates800BAF24West = axisWest;
Vec AnimalStates800BAF24East = axisEast;

typedef AnimalStates800BAF24 Owner;

CommandStateEntry<AnimalStates800BAF24, s32 (AnimalStates800BAF24::*)(StateEvent*)> animalStates800BAF24Table[] = {
    {&Owner::BeginCompanionWalk, &Owner::AdvanceCompanionWalk, &Owner::UpdateCompanionWalkGoals, &Owner::fn_800B8488, &Owner::HandleCompanionGroupMovementEvent},
    {&Owner::PlayCompanionWalkInterruption, &Owner::fn_800B84EC, &Owner::ResumeCompanionWalkWhenReady, &Owner::fn_800B8538, &Owner::HandleCompanionGroupMovementEvent},
    {&Owner::BeginCompanionTimedRest, &Owner::UpdateCompanionRestIllness, &Owner::CheckCompanionRestDeadline, &Owner::fn_800B88E0, &Owner::HandleCompanionInteraction},
    {&Owner::BeginCompanionIdleRest, &Owner::fn_800B8954, &Owner::UpdateCompanionIdleRest, &Owner::fn_800B8994, &Owner::HandleCompanionInteraction},
    {&Owner::BeginCompanionPostRest, &Owner::fn_800B86CC, &Owner::UpdateCompanionPostRest, &Owner::fn_800B87B8, &Owner::HandleCompanionGroupMovementEvent},
    {&Owner::BeginCompanionStanding, &Owner::fn_800B85AC, &Owner::UpdateCompanionStanding, &Owner::fn_800B8658, &Owner::HandleCompanionGroupMovementEvent},
    {&Owner::BeginCompanionAutoFeeding, &Owner::NotifyCompanionFeedTarget, &Owner::FinishCompanionAutoFeeding, &Owner::fn_800B8BA8, &Owner::HandleCompanionInteraction},
    {&Owner::BeginCompanionFeedFallback, &Owner::fn_800B8C24, &Owner::AdvanceCompanionFeedFallback, &Owner::fn_800B8C6C, &Owner::HandleCompanionInteraction},
    {&Owner::PlayCompanionFeedFallbackReaction, &Owner::fn_800B8CB4, &Owner::FinishCompanionFeedFallback, &Owner::fn_800B8D14, &Owner::HandleCompanionInteraction},
    {&Owner::BeginCompanionChase, &Owner::AdvanceCompanionChase, &Owner::FinishCompanionChase, &Owner::BroadcastCompanionChaseTarget, &Owner::HandleCompanionInteraction},
    {&Owner::PlayCompanionArrivalAction, &Owner::fn_800B9004, &Owner::FinishCompanionArrivalAction, &Owner::fn_800B9050, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::fn_800B9054, &Owner::fn_800B9058, &Owner::fn_800B905C, &Owner::fn_800B9060, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::PlayCompanionMedicineReaction, &Owner::fn_800B9088, &Owner::FinishCompanionMedicineReaction, &Owner::fn_800B90D4, &Owner::IgnoreCompanionActionEvents},
    {&Owner::ResetCompanionDialoguePhase, &Owner::fn_800B90E4, &Owner::fn_800B90E8, &Owner::fn_800B90EC, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::OpenCompanionDialogueMessage, &Owner::fn_800B9174, &Owner::AdvanceCompanionDialogue, &Owner::fn_800B924C, &Owner::IgnoreCompanionActionEvents},
    {&Owner::BeginCompanionTalkReaction, &Owner::fn_800B9298, &Owner::FinishCompanionTalkReaction, &Owner::fn_800B92E4, &Owner::IgnoreCompanionActionEvents},
    {&Owner::ResetCompanionDialoguePhase, &Owner::fn_800B90E4, &Owner::fn_800B90E8, &Owner::fn_800B90EC, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::OpenCompanionDialogueMessage, &Owner::fn_800B9174, &Owner::AdvanceCompanionDialogue, &Owner::fn_800B924C, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B92E8, &Owner::fn_800B92EC, &Owner::RestoreCompanionAfterDialogue, &Owner::fn_800B9314, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B9318, &Owner::fn_800B931C, &Owner::fn_800B9320, &Owner::fn_800B9324, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::BeginCompanionPetting, &Owner::fn_800B9370, &Owner::FinishCompanionPetting, &Owner::fn_800B93BC, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B93C0, &Owner::fn_800B93C4, &Owner::fn_800B93C8, &Owner::fn_800B93CC, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::BeginCompanionWashing, &Owner::fn_800B948C, &Owner::FinishCompanionWashing, &Owner::fn_800B94D8, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B94DC, &Owner::fn_800B94E0, &Owner::fn_800B94E4, &Owner::fn_800B94E8, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::BeginCompanionBrushing, &Owner::fn_800B952C, &Owner::FinishCompanionBrushing, &Owner::fn_800B9578, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B957C, &Owner::fn_800B9580, &Owner::fn_800B9584, &Owner::fn_800B9588, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::StartGoatMilking, &Owner::fn_800B95E8, &Owner::fn_800B95EC, &Owner::FinishGoatMilking, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B96D0, &Owner::fn_800B96D4, &Owner::fn_800B96D8, &Owner::fn_800B96DC, &Owner::ResumeCompanionOnSignal},
    {&Owner::fn_800B96E0, &Owner::fn_800B96E4, &Owner::fn_800B96E8, &Owner::fn_800B96EC, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::fn_800B96F0, &Owner::fn_800B96F4, &Owner::NotifyCompanionTargetAndAdvance, &Owner::fn_800B97A4, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B97A8, &Owner::fn_800B97AC, &Owner::fn_800B97B0, &Owner::fn_800B97B4, &Owner::ResumeCompanionOnSignal},
    {&Owner::fn_800B97B8, &Owner::fn_800B97BC, &Owner::fn_800B97C0, &Owner::fn_800B97C4, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::StartCompanionShownItemReaction, &Owner::fn_800B980C, &Owner::fn_800B9810, &Owner::FinishCompanionShownItemReaction, &Owner::IgnoreCompanionActionEvents},
    {&Owner::StartCompanionHandFeeding, &Owner::fn_800B9954, &Owner::fn_800B9958, &Owner::fn_800B995C, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::fn_800B9960, &Owner::fn_800B9964, &Owner::fn_800B9968, &Owner::FinishCompanionHandFeeding, &Owner::IgnoreCompanionActionEvents},
    {&Owner::StartCompanionAnnoyance, &Owner::fn_800B9ACC, &Owner::fn_800B9AD0, &Owner::fn_800B9AD4, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::PlayCompanionAnnoyanceReaction, &Owner::fn_800B9B1C, &Owner::FinishCompanionAnnoyanceReaction, &Owner::fn_800B9B68, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B9B6C, &Owner::fn_800B9B70, &Owner::fn_800B9B74, &Owner::fn_800B9B78, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::ShearSheep, &Owner::fn_800B9C5C, &Owner::FinishSheepShearing, &Owner::fn_800B9C84, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B9C88, &Owner::fn_800B9C8C, &Owner::fn_800B9C90, &Owner::fn_800B9C94, &Owner::AdvanceCompanionInteractionOnSignal},
    {&Owner::PlayCompanionRefusalReaction, &Owner::fn_800B9CBC, &Owner::fn_800B9CC0, &Owner::FinishCompanionRefusalReaction, &Owner::IgnoreCompanionActionEvents},
    {&Owner::fn_800B9C88, &Owner::fn_800B9C8C, &Owner::fn_800B9C90, &Owner::fn_800B9C94, &Owner::AdvanceCompanionCareOnSignal},
    {&Owner::PlayCompanionWashingRefusal, &Owner::fn_800B9DAC, &Owner::FinishCompanionWashingRefusal, &Owner::fn_800B9DF8, &Owner::IgnoreCompanionActionEvents},
    {&Owner::StartCompanionGuide, &Owner::UpdateCompanionGuide, &Owner::fn_800B9EE4, &Owner::FindCompanionGuideExit, &Owner::HandleCompanionGuideEvent},
    {&Owner::StartCompanionGuideDelay, &Owner::CountCompanionGuideDelay, &Owner::FinishCompanionGuideDelay, &Owner::fn_800BA03C, &Owner::HandleCompanionGuideEvent},
    {&Owner::StartCompanionGuideTurn, &Owner::TurnGuidedCompanion, &Owner::CheckCompanionGuideTimeout, &Owner::fn_800BA138, &Owner::HandleCompanionGuideTurnEvent},
    {&Owner::StartCompanionExitApproach, &Owner::UpdateCompanionExitApproach, &Owner::FinishCompanionExitApproach, &Owner::fn_800BA284, &Owner::IgnoreCompanionActionEvents},
    {&Owner::StartCompanionExitCrossing, &Owner::UpdateCompanionExitCrossing, &Owner::FinishCompanionRoomChange, &Owner::fn_800BA5DC, &Owner::IgnoreCompanionActionEvents},
};

#ifdef AWL_HOST
typedef FieldEvent AnimalEvent;

struct LivestockGuideRequest {
    Vec position;
    Vec direction;
    s32 mode;
};

namespace {
#else
#include "game/AnimalEvent.h"

namespace {
struct CompanionData : AnimalType {
    AnimalMovement movement;
    u8 field6C[0x30];
    s32 feed;
    u8 fieldA0[0x20];
    u8 handFed;
    u8 fieldC1[0x67];
    s32 targetId;
    u8 field12C[0x38];
    s32 form;

    s32 Kind() const {
        return kind;
    }

    s32 TargetId() const {
        return targetId;
    }
};

struct CompanionController {
    u8 field00[0x14];
    AnimalOwner* owner;
    u8 field18[0x18];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    CompanionData* animal;
    s32 state;
    u8* display;
    LinkedMapObject collision;
    s32 previous;
    s32 target;
    s32 feedTarget;
    s32 item;
    AnimalAction action;
    s32 dialogueStep;
    u8 field138[4];
    LivestockGuide guide;
    s32 changePoint;
    Vec exitDirection;
    u32 timer;
    u8 notified;
};
#endif

struct MovementTarget {
    s32 id;
    AnimalMovement::Target point;
};

struct AnimalProduct {
    s32 kind;
    s32 count;
};
} // namespace

struct ItemGroups;

extern "C" {
#ifdef AWL_HOST
bool IsDialogueWindowActive();
Barn* GetEventBarn(void*);
s32 SendActorMessage(AnimalEvent*);
void AdvanceLivestockGuide(LivestockGuide*, MapObjectBase*, Vec*, Vec*, const Vec*, const Vec*);
u8 FindLivestockGuideExit(LivestockGuide*, u8, s32*, Vec*, Vec*, const Vec*, const Vec*, const s32*);
void ResetLivestockGuideCounters(LivestockGuide*);
void TurnLivestockGuide(LivestockGuide*, Vec*, const Vec*);
#endif
extern ItemGroups* gItemGroups;
extern const MovementTarget lbl_80250438;
extern s32 lbl_80347378;
extern void* gDialogTask;
extern u8* gSaveGame;
extern void* gMapItemObjects;

void SpawnMapItem(void*, s32, s32, const Vec*, const Vec*);
s32 SetActorPosition(void*, Vec*);
s32 SetActorLocation(void*, s32, Vec*);
u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, void*, Vec*, Vec*, s32*, s32, u32, const Vec*, const Vec*,
               f32, f32, f32);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
void FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);
void QueueLivestockPalette(s32, s32, u8, s32, u8);
void LoadPendingLivestockPalettes();
void LoadLivestockModelSlot(void*, s32, s32, s32);
void SpawnAnimalMedicineEffect(CompanionController*, s32, const Vec*, const Vec*);
u8 TryTakeBarnFeed(void*, s32*, s32*, s32, s32);
void SetCompanionState(void*, s32);
void ApplyCompanionMotionCommand(void*, s32);
void AdvanceCompanionState(void*);
void MarkGoatMilked(void*);
s32 SelectGoatMilkItem(const void*);
void ApplyCompanionMedicine(CompanionData*, AnimalAction*);
void SetCompanionAnnoyanceReaction(CompanionData*, AnimalAction*, s32);
bool TryStartGoatFollow(void*, s32, const Vec*);
bool TryStartSheepFollowOrChase(void*, bool*, s32, const Vec*);
void ResetSheepAfterShearing(void*);
s32 GetSheepWoolItem(const void*);
s32 ChooseCompanionFeedingMotion(void*, const Vec*, const Vec*, s32, u8, u8, s32);
s32 ChooseCompanionRoamingMotion(void*);
void CopyCompanionActionPreset(CompanionData*, AnimalAction*, s32);
u8 IsSheepWoolReady(const void*);
s32 HandleGoatMilkingRequest(CompanionController*, const AnimalEvent*);
u8 IsCurrentMotionFinished(void*);

#ifdef AWL_HOST
static inline bool MotionFinished(CompanionController* self) {
    return IsCurrentMotionFinished(&self->display->playback);
}
static inline s32 EventCode(const AnimalEvent* event) { return event->kind; }
static inline const void* EventData(const AnimalEvent* event) {
    return reinterpret_cast<const void*>(event->data);
}
#else
#define MotionFinished(self) IsCurrentMotionFinished((self)->display + 0x54)
#define EventCode(event) (event)->code
#define EventData(event) (event)->data
#endif

static inline s32 SendTo(CompanionController* self, s32 code, s32 id) {
#ifdef AWL_HOST
    AnimalEvent event(id, code, self->id);
#else
    AnimalEvent event(self->owner->id, code, NULL, id, 0, origin, 0.0f);
#endif
    return SendActorMessage(&event);
}

void NotifyCompanionFeedTarget(CompanionController* self) {
    if (self->timer % 10 == 0) {
        SendTo(self, 28, self->feedTarget);
    }
    ++self->timer;
}

void FinishCompanionAutoFeeding(CompanionController* self) {
    if (MotionFinished(self)) {
        SendTo(self, 27, self->feedTarget);
        SetCompanionState(self, 5);
    }
}

void BroadcastCompanionChaseTarget(CompanionController* self) {
    if (!self->notified) {
        MovementTarget target = lbl_80250438;
        CompanionData* animal = self->animal;
#ifdef AWL_HOST
        target.id = animal->stat128.value;
#else
        target.id = animal->targetId;
#endif
        target.point = animal->movement.target;
        {
#ifdef AWL_HOST
            AnimalEvent event(-1, 43, self->id, &target);
            event.room = self->room;
            event.position = self->position;
            event.radius = 5.0f;
#else
            AnimalEvent event(self->owner->id, 43, &target, -1, self->room, self->position, 5.0f);
#endif
            SendActorMessage(&event);
        }
        self->notified = 1;
    }
}

void UpdateCompanionWalkGoals(CompanionController* self, u32 flags) {
    if (!self->animal->movement.arrived) {
        s32 motion = ChooseCompanionFeedingMotion(self->animal, &self->position, &self->direction, self->room, 1, 0,
#ifdef AWL_HOST
                                 self->id);
#else
                                 self->owner->id);
#endif
        if (motion != 10) {
            ApplyCompanionMotionCommand(self, motion);
            return;
        }
    }

    CompanionData* animal = self->animal;
    u8* save = gSaveGame;
    if (!animal->movement.arrived) {
        s32 mode = animal->movement.mode;
        if (mode < 15 && mode >= 12) {
            return;
        }
        bool changed = false;
        if (flags & 4) {
            if (animal->kind == 24) {
                bool chase;
                changed = TryStartSheepFollowOrChase(animal, &chase, self->room, &self->position);
                if (chase) {
                    SetCompanionState(self, 9);
                    return;
                }
            } else {
                changed = TryStartGoatFollow(animal, self->room, &self->position);
            }
        }
        if (changed) {
            SetCompanionState(self, 0);
        } else if (self->animal->movement.mode == 20) {
            ApplyCompanionMotionCommand(self, ChooseCompanionRoamingMotion(self->animal));
        }
        return;
    }

    s32 stall;
    switch (animal->movement.mode) {
    case 12:
        stall = s8(animal->movement.stall);
        goto feed;
    case 13:
#ifdef AWL_HOST
        stall = GetEventBarn(save)->Find(animal->id);
#else
        stall = Field<Barn>(save, 0x123D0).Find(animal->id);
#endif
    feed:
#ifdef AWL_HOST
        if (TryTakeBarnFeed(self, &self->feedTarget, &self->item, self->id, stall)) {
#else
        if (TryTakeBarnFeed(self, &self->feedTarget, &self->item, self->owner->id, stall)) {
#endif
            SetCompanionState(self, 6);
        } else {
            SetCompanionState(self, 7);
        }
        return;
    case 14: {
        s32 id;
        s32 group = 4;
        s32 status = 3;
#ifdef AWL_HOST
        if (FindNearestActorTarget(gItemGroups, &id, &group, NULL, NULL, NULL, NULL, self->group, 0,
#else
        if (FindNearestActorTarget(gItemGroups, &id, &group, NULL, NULL, NULL, NULL, self->owner->area, 0,
#endif
                        &self->position, &self->direction, 0.7853982f, 0.0f, 3.0f)) {
            status = SendTo(self, 21, id);
        }
        if (status == 0) {
            self->item = 3;
            SetCompanionState(self, 6);
        } else {
            SetCompanionState(self, 7);
        }
        return;
    }
    case 19:
        CopyCompanionActionPreset(animal, &self->action, 7);
        SetCompanionState(self, 10);
        return;
    case 2:
        CopyCompanionActionPreset(animal, &self->action, 8);
        SetCompanionState(self, 10);
        return;
    case 3:
        SetCompanionState(self, 7);
        return;
    case 0:
    case 20:
    default:
        SetCompanionState(self, 5);
        return;
    }
}

static inline void NotifyTarget(CompanionController* self, s32 code, s32 target, void* data = NULL) {
#ifdef AWL_HOST
    AnimalEvent event(target, code, self->id, data);
#else
    AnimalEvent event(self->owner->id, code, data, target, 0, origin, 0.0f);
#endif
    SendActorMessage(&event);
}

void AdvanceCompanionDialogue(CompanionController* self) {
#ifdef AWL_HOST
    if (!IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) == 0) {
#endif
        if (self->dialogueStep >= 0) {
            SetCompanionState(self, 14);
        } else {
            NotifyTarget(self, 28, self->target);
            AdvanceCompanionState(self);
        }
    }
}

void FinishGoatMilking(CompanionController* self) {
    if (MotionFinished(self)) {
        AnimalProduct product;
        product.kind = SelectGoatMilkItem(self->animal);
        product.count = 1;
        NotifyTarget(self, 28, self->target, &product);
        MarkGoatMilked(self->animal);
        AdvanceCompanionState(self);
    }
}

void NotifyCompanionTargetAndAdvance(CompanionController* self) {
    NotifyTarget(self, 28, self->target);
    AdvanceCompanionState(self);
}

static inline void FinishAction(CompanionController* self) {
    if (MotionFinished(self)) {
        NotifyTarget(self, 28, self->target);
        SetCompanionState(self, self->previous);
    }
}

void FinishCompanionShownItemReaction(CompanionController* self) {
    FinishAction(self);
}

void FinishCompanionHandFeeding(CompanionController* self) {
    if (MotionFinished(self)) {
        NotifyTarget(self, 28, self->target);
        NotifyTarget(self, 30, self->target);
        SetCompanionState(self, self->previous);
    }
}

void ShearSheep(CompanionController* self) {
    if (IsSheepWoolReady(self->animal)) {
        void* items = gMapItemObjects;
        SpawnMapItem(items, GetSheepWoolItem(self->animal), self->room, &self->position, &unitZ);
        ResetSheepAfterShearing(self->animal);
        self->animal->form = 0;

        CompanionData* animal = self->animal;
        s32 kind = animal->kind;
        s32 id = animal->id;
        u8 state = animal->State();
        QueueLivestockPalette(id - 0x31, kind, state, 0, 0);
        LoadPendingLivestockPalettes();
#ifdef AWL_HOST
        self->display->Release();
#else
        reinterpret_cast<Method0<0, 8, void>*>(self->display)->Invoke();
#endif
        LoadLivestockModelSlot(self->display, self->animal->id, self->animal->Kind(), 0);
    }
}

void FinishCompanionRefusalReaction(CompanionController* self) {
    FinishAction(self);
}

void UpdateCompanionGuide(CompanionController* self) {
    Vec position;
    Vec direction;
    AdvanceLivestockGuide(&self->guide, &self->collision, &position, &direction,
                          &self->position, &self->direction);
#ifdef AWL_HOST
    SetActorPosition(self->LocationLink(), &position);
#else
    SetActorPosition(self->placement, &position);
#endif
    self->direction = direction;
}

void FindCompanionGuideExit(CompanionController* self) {
    Vec position;
    Vec direction;
    Vec* current = &self->position;
    if (FindLivestockGuideExit(&self->guide, 0, &self->changePoint, &position, &direction,
#ifdef AWL_HOST
                               current, &self->direction, &self->group)) {
#else
                               current, &self->direction, &self->owner->area)) {
#endif
        SetAnimalPointTarget(&self->animal->movement, &position, self->room, current);
        self->exitDirection = direction;
        SetCompanionState(self, 46);
    }
}

void TurnGuidedCompanion(CompanionController* self) {
    Vec direction;
    TurnLivestockGuide(&self->guide, &direction, &self->direction);
    self->direction = direction;
}

void StartCompanionExitApproach(CompanionController* self) {
#ifdef AWL_HOST
    SendTo(self, 46, MapChangePoint(self->changePoint).ObjectId());
#else
    s32 sender = self->owner->id;
    AnimalEvent event(sender, 46, NULL, MapChangePoint(self->changePoint).ObjectId(), 0, origin,
                      0.0f);
    SendActorMessage(&event);
#endif
}

void FinishCompanionRoomChange(CompanionController* self) {
    if (self->animal->movement.arrived) {
        MapChangePoint point(self->changePoint);
        Vec position = point.record->position;
        s32 room = point.Room();
        position.y = gMapWorld->RoomHeight(room, &position);
#ifdef AWL_HOST
        self->SetLocation(room, &position);
        self->direction = point.record->direction;
        SendTo(self, 47, point.ObjectId());
        SendTo(self, 27, point.ObjectId());
#else
        SetActorLocation(self->placement, room, &position);
        self->direction = point.record->direction;
        {
            s32 sender = self->owner->id;
            AnimalEvent event(sender, 47, NULL, point.ObjectId(), 0, origin, 0.0f);
            SendActorMessage(&event);
        }
        {
            s32 sender = self->owner->id;
            AnimalEvent event(sender, 27, NULL, point.ObjectId(), 0, origin, 0.0f);
            SendActorMessage(&event);
        }
#endif
        Vec result;
        FindNearbyMapPlacement(gMapWorld, &result, self->room, position, 45, 2, 4, 0, unitZ, 2.0f, 10.0f,
                    1.5f);
        result.y = gMapWorld->RoomHeight(room, &result);
#ifdef AWL_HOST
        SetActorPosition(self->LocationLink(), &result);
#else
        SetActorPosition(self->placement, &result);
#endif
        ResetAnimalMovement(&self->animal->movement);
        SetCompanionState(self, 5);
    }
}

static inline void SetRequest(CompanionController* self, LivestockGuideRequest request) {
#ifdef AWL_HOST
    self->guide.position = request.position;
    self->guide.direction = request.direction;
    self->guide.mode = request.mode;
#else
    SetLivestockGuideRequest(&self->guide.request, &request);
#endif
}

static inline bool IsSick(CompanionData* animal) {
    return animal->Sick();
}

s32 HandleCompanionInteraction(CompanionController* self, const AnimalEvent* event) {
    s32 previous = self->target;
    self->target = event->sender;
    switch (EventCode(event)) {
    case 6:
        if (self->state == 2 || self->state == 3) {
            SetCompanionState(self, 16);
        } else {
            SetCompanionState(self, 13);
        }
        return 0;
    case 19:
        if (self->state == 2 || self->state == 3) {
            SetCompanionState(self, 35);
        } else {
            SetCompanionState(self, 19);
        }
        return 0;
    case 17:
        if (self->state == 2) {
            SetCompanionState(self, 35);
        } else if (IsSick(self->animal)) {
            SetCompanionAnnoyanceReaction(self->animal, &self->action, 2);
            SetCompanionState(self, 41);
        } else {
            switch (self->state) {
            case 3:
                SetCompanionState(self, 35);
                self->previous = 4;
                break;
            case 4:
            case 5:
            case 6:
                SetCompanionState(self, 21);
                break;
            case 0:
                SetCompanionState(self, 21);
                self->previous = 5;
                break;
            default:
                return 2;
            }
        }
        return 0;
    case 1:
        if (s32(itemTable[event->item].category) == 6) {
            if (self->state == 2) {
                SetCompanionState(self, 35);
            } else if (IsSick(self->animal)) {
                SetCompanionAnnoyanceReaction(self->animal, &self->action, 2);
                SetCompanionState(self, 39);
                self->previous = 4;
            } else {
                switch (self->state) {
                case 3:
                case 4:
                case 5:
                case 6:
                    SetCompanionState(self, 37);
                    break;
                case 0:
                    SetCompanionState(self, 37);
                    self->previous = 5;
                    break;
                default:
                    return 2;
                }
            }
        } else {
            switch (event->item) {
            case 5:
                SpawnAnimalMedicineEffect(self, self->room, &self->position, &self->direction);
                ApplyCompanionMedicine(self->animal, &self->action);
                SetCompanionState(self, 11);
                break;
            case 1278:
                if (self->state == 2) {
                    SetCompanionState(self, 35);
                } else if (IsSick(self->animal)) {
                    SetCompanionState(self, 23);
                    self->previous = 4;
                } else {
                    switch (self->state) {
                    case 3:
                        SetCompanionState(self, 35);
                        self->previous = 4;
                        break;
                    case 4:
                    case 5:
                    case 6:
                        SetCompanionState(self, 23);
                        break;
                    case 0:
                        SetCompanionState(self, 23);
                        self->previous = 5;
                        break;
                    default:
                        return 2;
                    }
                }
                break;
            case 1272:
            case 1273:
                return HandleGoatMilkingRequest(self, event);
            }
        }
        return 0;
    case 4: {
        if (self->state == 2 || self->state == 3 || self->state == 6) {
            return 2;
        }
        self->item = event->item;
        s32 itemId = self->item;
        const ItemInfo* item = itemTable;
        item = &itemTable[itemId];
        if (!(item->flags & 2) && !(item->flags & 4)) {
            if (IsSick(self->animal)) {
                return 2;
            }
            SetCompanionState(self, 31);
            return 0;
        }
        if (self->item == 3) {
            if (!self->animal->handFed) {
                SetCompanionState(self, 33);
            } else {
                SetCompanionAnnoyanceReaction(self->animal, &self->action, 1);
                SetCompanionState(self, 39);
            }
            return 0;
        }
        switch (GetAnimalItemReaction(&item, 3)) {
        case 3:
        case 4:
            return 2;
        case 2:
            if (IsSick(self->animal)) {
                return 2;
            }
            CopyCompanionActionPreset(self->animal, &self->action, 6);
            SetCompanionState(self, 39);
            return 0;
        case 1:
            SetCompanionAnnoyanceReaction(self->animal, &self->action, 1);
            SetCompanionState(self, 39);
            break;
        case 0:
        default: {
#ifdef AWL_HOST
            s32 hungry = self->animal->feed.value < lbl_80347378 ? 1 : 0;
#else
            s32 hungry = self->animal->feed < lbl_80347378 ? 1 : 0;
#endif
            if (hungry) {
                SetCompanionState(self, 33);
            } else {
                SetCompanionAnnoyanceReaction(self->animal, &self->action, 1);
                SetCompanionState(self, 39);
            }
            break;
        }
        }
        return 0;
    }
    case 22:
        return HandleGoatMilkingRequest(self, event);
    case 23: {
        const LivestockGuideRequest& request = *static_cast<const LivestockGuideRequest*>(EventData(event));
        LivestockGuideRequest change = request;
        SetRequest(self, request);
        if (change.mode == 0) {
            SetCompanionState(self, 44);
            ResetLivestockGuideCounters(&self->guide);
        } else {
            SetCompanionState(self, 43);
        }
        return 0;
    }
    case 0:
    default:
        self->target = previous;
        return 3;
    }
}

s32 HandleCompanionGroupMovementEvent(CompanionController* self, const AnimalEvent* event) {
    if (EventCode(event) == 43) {
        const MovementTarget* target = static_cast<const MovementTarget*>(EventData(event));
#ifdef AWL_HOST
        if (target->id >= self->animal->stat128.value) {
#else
        if (target->id >= self->animal->TargetId()) {
#endif
            SetAnimalGroupTarget(&self->animal->movement, &target->point.position, self->room,
                        &self->position);
            self->animal->movement.speed =
                2.5f * ActorSpeed(self->animal->kind, ActorSpeed::Group).Get() / 30.0f;
            SetCompanionState(self, 9);
        }
        return 1;
    }
    return HandleCompanionInteraction(self, event);
}

s32 HandleCompanionGuideEvent(CompanionController* self, const AnimalEvent* event) {
    if (EventCode(event) == 44) {
        SetRequest(self, *static_cast<const LivestockGuideRequest*>(EventData(event)));
        return 0;
    }
    SetCompanionState(self, self->previous);
    return 3;
}

s32 HandleCompanionGuideTurnEvent(CompanionController* self, const AnimalEvent* event) {
    if (EventCode(event) == 44) {
        SetRequest(self, *static_cast<const LivestockGuideRequest*>(EventData(event)));
        ResetLivestockGuideCounters(&self->guide);
        return 0;
    }
    return 3;
}
}
