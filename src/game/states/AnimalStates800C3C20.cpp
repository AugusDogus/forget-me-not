#include "game/ActorSpeed.h"
#include "game/BirdActions.h"
#include "game/BirdRecord.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/GameTime.h"
#include "game/Item.h"
#include "game/MapObject.h"
#include "game/MapWorld.h"
#include "game/Task.h"
#include "game/states/AnimalStates800C3C20.h"

#ifdef AWL_HOST
#include "game/ActorModel.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

typedef AnimalStates800C3C20 Owner;

CommandStateEntry<AnimalStates800C3C20> animalStates800C3C20Table[] = {
    {&Owner::StartBirdMovement, &Owner::UpdateBirdMovement, &Owner::ChooseMovingBirdAction, &Owner::fn_800C190C, &Owner::HandleBirdInteractionEvent},
    {&Owner::PlayBirdMovementAction, &Owner::fn_800C1988, &Owner::ResumeBirdMovementAfterAction, &Owner::fn_800C19D4, &Owner::HandleBirdInteractionEvent},
    {&Owner::StartBirdNightRestMotion, &Owner::fn_800C1A64, &Owner::CheckBirdNightRestDeadline, &Owner::fn_800C1ABC, &Owner::HandleBirdInteractionEvent},
    {&Owner::PlayBirdRestAction, &Owner::fn_800C1B4C, &Owner::DispatchRestingBirdCommand, &Owner::fn_800C1B8C, &Owner::HandleBirdInteractionEvent},
    {&Owner::PlayBirdArrivalMotion, &Owner::fn_800C1C1C, &Owner::FinishBirdArrivalMotion, &Owner::fn_800C1C68, &Owner::HandleBirdInteractionEvent},
    {&Owner::StartStationaryBirdMotion, &Owner::UpdateStationaryBirdTexture, &Owner::UpdateBirdRestAndEggLaying, &Owner::fn_800C205C, &Owner::HandleBirdInteractionEvent},
    {&Owner::StartBirdIdleMotion, &Owner::UpdateIdleBirdTexture, &Owner::DispatchIdleBirdCommand, &Owner::fn_800C2174, &Owner::HandleBirdInteractionEvent},
    {&Owner::StartCarriedBirdMotion, &Owner::UpdateCarriedBirdTexture, &Owner::UpdateCarriedBirdAction, &Owner::fn_800C22B8, &Owner::HandleBirdInteractionEvent},
    {&Owner::StartCarriedBirdNightRestMotion, &Owner::fn_800C2348, &Owner::CheckCarriedBirdNightRestDeadline, &Owner::fn_800C23A0, &Owner::HandleBirdInteractionEvent},
    {&Owner::PlayCarriedBirdRestAction, &Owner::fn_800C2430, &Owner::DispatchRestingCarriedBirdCommand, &Owner::fn_800C2470, &Owner::HandleBirdInteractionEvent},
    {&Owner::fn_800C2474, &Owner::fn_800C2478, &Owner::fn_800C247C, &Owner::fn_800C2480, &Owner::AdvanceBirdActionWithoutReply},
    {&Owner::ShowBirdTreatmentIcon, &Owner::fn_800C24E4, &Owner::FinishBirdTreatment, &Owner::fn_800C250C, &Owner::IgnoreBusyBirdEvent},
    {&Owner::PrepareBirdItemReaction, &Owner::fn_800C2584, &Owner::fn_800C2588, &Owner::fn_800C258C, &Owner::AdvanceBirdActionWithDeferredReply},
    {&Owner::PlayBirdItemReaction, &Owner::fn_800C25D4, &Owner::fn_800C25D8, &Owner::FinishBirdItemReaction, &Owner::IgnoreBusyBirdEvent},
    {&Owner::StartBirdHandFeeding, &Owner::fn_800C26C4, &Owner::fn_800C26C8, &Owner::fn_800C26CC, &Owner::AdvanceBirdActionWithDeferredReply},
    {&Owner::PlayBirdHandFeedingMotion, &Owner::fn_800C2744, &Owner::fn_800C2748, &Owner::FinishBirdHandFeeding, &Owner::IgnoreBusyBirdEvent},
    {&Owner::PrepareBirdPickup, &Owner::fn_800C2884, &Owner::fn_800C2888, &Owner::fn_800C288C, &Owner::AdvanceBirdActionWithoutReply},
    {&Owner::PlayBirdPickupMotion, &Owner::fn_800C2990, &Owner::FinishBirdPickup, &Owner::fn_800C2A18, &Owner::HandleCarriedBirdRelease},
    {&Owner::PrepareBirdPickup, &Owner::fn_800C2884, &Owner::fn_800C2888, &Owner::fn_800C288C, &Owner::AdvanceBirdActionWithDeferredReply},
    {&Owner::StartBirdPickupDialogue, &Owner::fn_800C2AF8, &Owner::fn_800C2AFC, &Owner::FinishBirdPickupDialogue, &Owner::HandleCarriedBirdRelease},
    {&Owner::fn_800C2BFC, &Owner::fn_800C2C00, &Owner::fn_800C2C04, &Owner::fn_800C2C08, &Owner::AdvanceBirdActionWithoutReply},
    {&Owner::PlaceCarriedBird, &Owner::fn_800C2CC4, &Owner::FinishBirdPlacement, &Owner::fn_800C2D4C, &Owner::IgnoreBusyBirdEvent},
    {&Owner::fn_800C2D50, &Owner::fn_800C2D54, &Owner::fn_800C2D58, &Owner::fn_800C2D5C, &Owner::AdvanceBirdActionWithoutReply},
    {&Owner::PlayCarriedBirdInteraction, &Owner::fn_800C2DA0, &Owner::fn_800C2DA4, &Owner::FinishCarriedBirdInteraction, &Owner::HandleCarriedBirdRelease},
    {&Owner::fn_800C2DF0, &Owner::fn_800C2DF4, &Owner::fn_800C2DF8, &Owner::fn_800C2DFC, &Owner::AdvanceBirdActionWithDeferredReply},
    {&Owner::PlayBirdLaunchPreparation, &Owner::fn_800C2EAC, &Owner::FinishBirdLaunchPreparation, &Owner::fn_800C2F70, &Owner::IgnoreBusyBirdEvent},
    {&Owner::StartBirdLaunch, &Owner::UpdateBirdLaunch, &Owner::CheckBirdLanding, &Owner::fn_800C32DC, &Owner::IgnoreBusyBirdEvent},
    {&Owner::StartBirdLandingWalk, &Owner::UpdateBirdLandingWalk, &Owner::FinishBirdLandingWalk, &Owner::fn_800C366C, &Owner::IgnoreBusyBirdEvent},
    {&Owner::fn_800C2F74, &Owner::fn_800C2F78, &Owner::fn_800C2F7C, &Owner::fn_800C2F80, &Owner::AdvanceBirdActionWithDeferredReply},
    {&Owner::StartTimedBirdReaction, &Owner::fn_800C3014, &Owner::FinishTimedBirdReaction, &Owner::fn_800C30D8, &Owner::IgnoreBusyBirdEvent},
    {&Owner::fn_800C30DC, &Owner::fn_800C30E0, &Owner::fn_800C30E4, &Owner::fn_800C30E8, &Owner::AdvanceBirdActionWithDeferredReply},
    {&Owner::StartBirdLaunch, &Owner::UpdateBirdLaunch, &Owner::CheckBirdLanding, &Owner::fn_800C32DC, &Owner::IgnoreBusyBirdEvent},
    {&Owner::StartBirdLandingWalk, &Owner::UpdateBirdLandingWalk, &Owner::FinishBirdLandingWalk, &Owner::fn_800C366C, &Owner::IgnoreBusyBirdEvent},
    {&Owner::fn_800C3670, &Owner::fn_800C3674, &Owner::fn_800C3678, &Owner::fn_800C367C, &Owner::AdvanceBirdActionWithoutReply},
    {&Owner::PlayRestingBirdInteraction, &Owner::fn_800C36C0, &Owner::fn_800C36C4, &Owner::FinishRestingBirdInteraction, &Owner::HandleCarriedBirdRelease},
};

using BirdActions::Action;

struct AnimalEvent {
    s32 sender;
    s32 code;
    void* data;
    s32 field0C;
    s32 target;
    s32 field14;
    s32 field18;
    s32 room;
    Vec position;
    f32 radius;

    AnimalEvent(s32 source, s32 kind, void* payload, s32 id, s32 area, const Vec& point, f32 range)
        : sender(source), code(kind), data(payload), field0C(0), target(id), field14(-1),
          field18(-1), room(area), position(point), radius(range) {}

    virtual ~AnimalEvent() {}
};

namespace {
enum AnimalFlagIndex { LastAnimalFlag = 64 - 29 };

struct Item {
    s32 kind;
};

#ifndef AWL_HOST
struct FlagBlock {
    s32 field00;
    PriorityMask mask;
};

struct Save {
    u8 field00[0x12078];
    FlagBlock flags;
    u8 field12098[0x124A8 - 0x12078 - sizeof(FlagBlock)];
    AnimalStat coopFeed;
    u8 field124B4[0x27E58 - 0x124B4];
    u8 items[8];
    u8 field27E60[0x29C78 - 0x27E60];
    Vec positions[65];
};
#endif

struct Placement {
    s32 room;
    Vec position;
    Vec direction;
    u8 flag;
};

struct Launch {
    Vec target;
    Vec direction;
    f32 distance;
};

struct Controller : BirdController {
    s32 effect;
    s32 target;
    s32 item;
    u32 finish;
    Placement placementRequest;
    Launch launch;
};
} // namespace

extern "C" {
#ifndef AWL_HOST
extern Save* gSaveGame;
#endif
extern const f32 lbl_8034AA58;
extern const f32 lbl_8034AA5C;
#ifdef AWL_HOST
bool IsDialogueWindowActive();
#else
extern void* gRuntimeState;
#endif
extern void* gDialogTask;
extern void* gIconManager;
extern void* gMapItemObjects;

u8 HasFreeMapDropSlot(void*);
u8 FindNearestMapDrop(void*, Vec*, s32, const Vec*, f32);
Item* FindMapDropByStamp(void*, u32);
u32 SpawnMapDrop(void*, s32, s32, const Vec*, s32);
void UnsetGameTime(GameTime*);
u8 IsGameTimeUnset(const GameTime*);
s32 SetActorPosition(void*, const Vec*);
s32 SendActorMessage(AnimalEvent*);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
f32 GetPoultryModelScale(s32);
f32 GetPoultryModelHeight(s32);
void PlayBirdActionMotion(AnimalDisplay*, s32, s32, bool, u8);
void PlayBirdActionMotionAtSpeed(AnimalDisplay*, s32, s32, bool, u8, f32);
void SetBirdModelTextureFrame(AnimalDisplay*, s32, s32);
void PlayAnimalSoundInCurrentRoom(u16, s32, const Vec*, s32, s32, u32*, f32);
void SpawnAnimalMedicineEffect(Controller*, s32, const Vec*, const Vec*);
void SetBirdState(Controller*, s32);
void DispatchBirdCommand(Controller*, s32);
void AdvanceBirdState(Controller*);
void PlayBirdAction(Controller*, const Action*);
u8 IsBirdInFieldObstacles(Controller*, s32, const Vec*);
s32 ChooseLaidEggItem(BirdData*);
s32 GetBirdStressMotionMode(const BirdData*);
void BeginBirdRest(BirdData*);
u8 TryTreatBird(BirdData*);
void ApplyBirdPlacementReaction(BirdData*, Action*);
void ChooseBirdMovementTarget(BirdData*, const Vec*, const Vec*, s32);
void StartBirdIncubationTimer(BirdData*);
s32 TrySelectSickBirdCommand(BirdData*);
s32 TrySelectBirdState5Command(BirdData*);
s32 TrySelectMovingBirdCommand(BirdData*);
s32 TrySelectRoamingBirdCommand(BirdData*);
s32 TrySelectSpecialBirdCommand(BirdData*);
void StartItemMotion(BirdController::Motion*, const Vec*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
void SetDialogueArgument(void*, s32, s32);
#ifndef AWL_HOST
s32 CountPendingBirdHatches(const FlagBlock*);
#endif
s32 CheckCoopOrderCapacity(s32*);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
u8 IsCurrentMotionFinished(void*);
}

#ifdef AWL_HOST
static inline void MoveBird(Controller* self, const Vec* position) {
    SetActorPosition(self->LocationLink(), position);
}

static inline bool BirdMotionFinished(Controller* self) {
    return IsCurrentMotionFinished(&self->display->playback);
}

static inline MapItemDataManager* SavedDrops() { return &gSaveGame->mapItems; }
#else
#define MoveBird(self, position) SetActorPosition((self)->placement, position)
#define BirdMotionFinished(self) IsCurrentMotionFinished((self)->display->animation)
#define SavedDrops() gSaveGame->items
#endif

namespace {
inline u8 TimerElapsed(const BirdData* bird) {
    if (bird->incubationTimer <= *gClock) {
        return 1;
    }
    return 0;
}

inline u8 TimerActive(const BirdData* bird) {
    if (IsGameTimeUnset(&bird->incubationTimer)) {
        return 0;
    }
    return 1;
}
} // namespace

extern "C" {
void StartBirdMovement(Controller* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 0);
    s32 room = self->room;
    s32 variant = self->animal->variant;
    f32 speed = self->animal->movement.speed;
    f32 rate = 30.0f * speed / (1.5f * GetPoultryModelScale(variant));
    Vec* position = &self->position;
    PlayBirdActionMotionAtSpeed(self->display, variant, 1, self->animal->Sick(), IsBirdInFieldObstacles(self, room, position),
                rate);
    ChooseBirdMovementTarget(self->animal, position, &self->direction, self->room);
}

void UpdateBirdMovement(Controller* self) {
    f32 speed = ActorSpeed(self->animal->variant, ActorSpeed::SmallGroup).Get();
    if (IsBirdInFieldObstacles(self, self->room, &self->position)) {
        speed *= 0.5f;
    }
    self->animal->movement.speed = speed / 30.0f;
    AnimalMovement* movement = &self->animal->movement;
    if (movement->mode == 20) {
        if (!AdvanceAnimalMovement(movement, true)) {
            Mtx rotation;
            Vec direction;
            direction = self->animal->movement.direction;
            PSMTXRotRad(rotation, 'y', 3.1415927f);
            PSMTXMultVec(rotation, &direction, &direction);
            SetBirdState(self, 6);
            self->direction = direction;
            MoveBird(self, &self->animal->movement.position);
            ResetAnimalMovement(&self->animal->movement);
            return;
        }
    } else {
        AdvanceAnimalMovement(movement, true);
    }
    Vec position = self->animal->movement.position;
    MoveBird(self, &position);
    self->direction = self->animal->movement.direction;
    s32 type = self->animal->variant;
    SetBirdModelTextureFrame(self->display, type, GetBirdStressMotionMode(self->animal));
    s32 room = self->room;
    s32 variant = self->animal->variant;
    f32 current = self->animal->movement.speed;
    f32 rate = 30.0f * current / (1.5f * GetPoultryModelScale(variant));
    PlayBirdActionMotionAtSpeed(self->display, variant, 1, self->animal->Sick(), IsBirdInFieldObstacles(self, room, &position),
                rate);
}

void ChooseMovingBirdAction(Controller* self) {
    if ((self->animal->variant == 2 || self->animal->variant == 4) &&
        self->animal->movement.mode != 18 && self->animal->parentId != -1) {
        Vec* position = &self->position;
        if (PSVECSquareDistance(&gSaveGame->positions[self->animal->parentId], position) <=
            lbl_8034AA58 * lbl_8034AA58) {
            SetAnimalFollowTarget(&self->animal->movement, 18, self->animal->parentId, self->room, position);
            SetBirdState(self, 0);
            return;
        }
    }
    if (self->animal->variant == 1 && self->animal->movement.mode != 21) {
        Vec target;
        Vec* position = &self->position;
        if (FindNearestMapDrop(SavedDrops(), &target, self->room, position, lbl_8034AA5C)) {
            AnimalMovement saved = self->animal->movement;
            SetAnimalTargetOnModeChange(&self->animal->movement, 15, &target, self->room, position, -1);
            bool moved = AdvanceAnimalMovement(&self->animal->movement, true);
            if (!self->animal->movement.arrived) {
                self->animal->movement = saved;
                if (!moved) {
                    // The original path rotates a local copy, then uses the target for direction.
                    Mtx rotation;
                    Vec direction = self->animal->movement.direction;
                    PSMTXRotRad(rotation, 'y', 3.1415927f);
                    PSMTXMultVec(rotation, &direction, &direction);
                    self->direction = target;
                    ChooseAlternateAnimalWanderTarget(&self->animal->movement, self->room, position, &self->direction);
                } else {
                    SetAnimalTargetOnModeChange(&self->animal->movement, 15, &target, self->room, position, -1);
                }
                SetBirdState(self, 0);
                return;
            }
            self->animal->movement = saved;
        }
    }
    AnimalMovement* movement = &self->animal->movement;
    if (!movement->arrived) {
        s32 command;
        switch (movement->mode) {
        default:
        case 21:
            command = TrySelectRoamingBirdCommand(self->animal);
            break;
        case 18:
            if (GetAnimalTargetDistanceSquared(movement) > lbl_8034AA58 * lbl_8034AA58) {
                ResetAnimalMovement(&self->animal->movement);
                SetBirdState(self, 6);
                return;
            }
        case 0:
        case 1:
        case 15:
            command = TrySelectMovingBirdCommand(self->animal);
            break;
        case 10:
            command = TrySelectSpecialBirdCommand(self->animal);
            break;
        }
        DispatchBirdCommand(self, command);
        return;
    }
    switch (movement->mode) {
    default:
    case 21:
        SetBirdState(self, 6);
        break;
    case 0: {
#ifdef AWL_HOST
        if (gSaveGame->coopFeed.feed.value != gSaveGame->coopFeed.feed.minimum) {
#else
        if (!gSaveGame->coopFeed.Empty()) {
#endif
            SetBirdState(self, 4);
            return;
        }
        s32 room = self->room;
        void* effects = gIconManager;
        CreateObjectIconForRoom(effects, 3, room, &self->position, 1, GetPoultryModelHeight(self->animal->variant), 1.0f);
        SetBirdState(self, 4);
        break;
    }
    case 1:
        SetBirdState(self, 4);
        break;
    case 15:
        StartBirdIncubationTimer(self->animal);
        SetBirdState(self, 5);
        break;
    case 18:
        SetBirdState(self, 4);
        break;
    }
}

static inline void ChooseAction(Controller* self) {
    DispatchBirdCommand(self, TrySelectBirdState5Command(self->animal));
}

void UpdateBirdRestAndEggLaying(Controller* self) {
    if (self->animal->shortDeadline <= *gClock) {
        BeginBirdRest(self->animal);
        SetBirdState(self, 2);
        return;
    }
    if (self->animal->Sick()) {
        DispatchBirdCommand(self, TrySelectSickBirdCommand(self->animal));
        return;
    }
    switch (self->animal->variant) {
    case 2:
    case 4:
        ChooseAction(self);
        return;
    case 3:
    default:
        if (self->animal->sex == 0) {
            ChooseAction(self);
            return;
        }
        if (TimerActive(self->animal)) {
            Item* egg = FindMapDropByStamp(SavedDrops(), self->animal->eggId);
            if (!egg) {
                UnsetGameTime(&self->animal->incubationTimer);
                return;
            }
            if (TimerElapsed(self->animal) && egg->kind == 30) {
#ifdef AWL_HOST
                EventFlags& flags = gSaveGame->eventFlags;
                s32 count;
                if (CheckCoopOrderCapacity(&count) == 0 && !flags.story.Test(54) && !flags.story.Test(55) &&
                    !flags.story.Test(66) && u32(count + CountPendingBirdHatches(&flags)) < 8) {
                    flags.story.Set(self->animal->id - 29);
                }
#else
                FlagBlock& flags = gSaveGame->flags;
                s32 count;
                if (CheckCoopOrderCapacity(&count) == 0 && !flags.mask.Get(54) && !flags.mask.Get(55) &&
                    !flags.mask.Get(66) && u32(count + CountPendingBirdHatches(&gSaveGame->flags)) < 8) {
                    AnimalFlagIndex index = AnimalFlagIndex(self->animal->id - 29);
                    gSaveGame->flags.mask[index].Set();
                }
#endif
            } else {
                DispatchBirdCommand(self, TrySelectSpecialBirdCommand(self->animal));
            }
            return;
        }
        if (self->animal->eggDeadline > *gClock) {
            ChooseAction(self);
            return;
        }
        if (!HasFreeMapDropSlot(SavedDrops())) {
            ChooseAction(self);
            return;
        }
        Vec* position = &self->position;
        if (!gMapWorld->OutsideAreas(self->room, position)) {
            ChooseAction(self);
            return;
        }
        s32 kind = ChooseLaidEggItem(self->animal);
        self->animal->eggId =
            SpawnMapDrop(gMapItemObjects, kind, self->room, position, self->animal->id);
        StartBirdIncubationTimer(self->animal);
    }
}

void ShowBirdTreatmentIcon(Controller* self) {
    s32 room = self->room;
    void* effects = gIconManager;
    CreateObjectIconForRoom(effects, self->effect, room, &self->position, 1, GetPoultryModelHeight(self->animal->variant),
                1.0f);
}

static inline void NotifyTarget(Controller* self, s32 target) {
#ifdef AWL_HOST
    AnimalEvent event(self->ActorNumber(), 28, NULL, target, 0, origin, 0.0f);
#else
    AnimalEvent event(self->owner->id, 28, NULL, target, 0, origin, 0.0f);
#endif
    SendActorMessage(&event);
}

static inline void FinishAction(Controller* self) {
    if (BirdMotionFinished(self)) {
        NotifyTarget(self, self->target);
        SetBirdState(self, self->previous);
    }
}

void FinishBirdItemReaction(Controller* self) {
    FinishAction(self);
}

void FinishBirdHandFeeding(Controller* self) {
    FinishAction(self);
}

static inline void DisableCollision(Controller* self) {
#ifdef AWL_HOST
    gRuntimeState->carriedModel = self->display->resources.model;
    self->collision.enabled = 0;
    gSaveGame->eventFlags.story.Set(self->animal->id - 29, false);
#else
    Field<s32>(gRuntimeState, 0x3EC) = Field<s32>(self->display, 0x14);
    self->collision.enabled = 0;
    AnimalFlagIndex index = AnimalFlagIndex(self->animal->id - 29);
    gSaveGame->flags.mask[index].value = 0;
#endif
}

void PrepareBirdPickup(Controller* self) {
    DisableCollision(self);
}

static inline void ShowDialog(void* dialog, s32 id) {
    SetDialogueArgument(dialog, 0, id - 49);
    TryOpenDialogueWindow(dialog, 1, 51, 5, -1, 112, 0, 0);
}

void StartBirdPickupDialogue(Controller* self) {
    DisableCollision(self);
    if (self->animal->Sick()) {
        ShowDialog(gDialogTask, self->animal->id);
    }
}

void PlayBirdPickupMotion(Controller* self) {
    s32 variant;
    s32 motion;
    if (self->previous == 5 && TimerActive(self->animal)) {
        motion = 11;
        PlayAnimalSoundInCurrentRoom(0xC9, self->room, &self->position, 127, 0, 0, 60.0f);
    } else if (self->previous == 2 || self->previous == 3) {
        motion = 3;
    } else {
        motion = 2;
    }
    variant = self->animal->variant;
    PlayBirdActionMotion(self->display, variant, motion, self->animal->Sick(),
                IsBirdInFieldObstacles(self, self->room, &self->position));
    ResetAnimalMovement(&self->animal->movement);
    UnsetGameTime(&self->animal->incubationTimer);
}

void FinishBirdPickupDialogue(Controller* self) {
#ifdef AWL_HOST
    if (!IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) == 0) {
#endif
        NotifyTarget(self, self->target);
        switch (self->previous) {
        case 2:
            SetBirdState(self, 8);
            break;
        case 3:
            SetBirdState(self, 9);
            break;
        default:
            SetBirdState(self, 7);
            break;
        }
    }
}

void PlaceCarriedBird(Controller* self) {
    if (self->previous != 9 && self->previous != 8 && !self->animal->field107) {
        Action action;
        ApplyBirdPlacementReaction(self->animal, &action);
        PlayBirdAction(self, &action);
    }
    Vec position = self->placementRequest.position;
    self->collision.Move(&position, &self->position, &position);
    MoveBird(self, &position);
    self->direction = self->placementRequest.direction;
    self->collision.enabled = 1;
}

static inline void PlayMotion(Controller* self, s32 motion) {
    s32 variant = self->animal->variant;
    PlayBirdActionMotion(self->display, variant, motion, self->animal->Sick(),
                IsBirdInFieldObstacles(self, self->room, &self->position));
}

void PlayBirdLaunchPreparation(Controller* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 3);
    PlayMotion(self, 5);
#ifdef AWL_HOST
    self->direction = gSaveGame->directions[0];
#else
    self->direction = Field<Vec>(gSaveGame, 0x29F84);
#endif
}

void FinishBirdLaunchPreparation(Controller* self) {
    if (BirdMotionFinished(self)) {
        NotifyTarget(self, self->target);
        AdvanceBirdState(self);
    }
}

void StartTimedBirdReaction(Controller* self) {
    s32 room = self->room;
    void* effects = gIconManager;
    f32 scale = GetPoultryModelHeight(self->animal->variant);
    Vec* position = &self->position;
    CreateObjectIconForRoom(effects, 3, room, position, 1, scale, 1.0f);
    PlayAnimalSoundInCurrentRoom(0xCC, self->room, position, 127, 0, 0, 60.0f);
    self->finish = GetFrameTime() + 1500;
}

void FinishTimedBirdReaction(Controller* self) {
    if (self->finish <= GetFrameTime()) {
        NotifyTarget(self, self->target);
        SetBirdState(self, 7);
    }
}

void StartBirdLaunch(Controller* self) {
    Vec velocity;
    Vec position;
#ifdef AWL_HOST
    GplInstance* instance = self->display->resources.model->object;
#else
    GplInstance* instance = Field<GplInstance*>(Field<void*>(self->display, 0x14), 0x14);
#endif
    MtxPtr matrix = instance->Matrix();
    Vec translation = {0.0f, 0.0f, 0.0f};
    translation.x = matrix[0][3];
    translation.y = matrix[1][3];
    translation.z = matrix[2][3];
    position = translation;
    PSVECSubtract(&self->launch.target, &position, &velocity);
    velocity.y = 0.0f;
    PSVECNormalize(&velocity, &velocity);
    self->direction = velocity;
    PSVECScale(&velocity, &velocity, 0.055f);
    velocity.y = 0.125f;
    StartItemMotion(&self->motion, &position);
    self->motion.velocity = velocity;
    Vec acceleration = {0.0f, -0.016f, 0.0f};
    self->motion.acceleration = acceleration;
    PlayMotion(self, 8);
    MoveBird(self, &self->motion.position);
}

void StartBirdLandingWalk(Controller* self) {
    s32 room = self->room;
    s32 variant = self->animal->variant;
    f32 speed = self->animal->movement.speed;
    f32 rate = 30.0f * speed / (1.5f * GetPoultryModelScale(variant));
    Vec* position = &self->position;
    PlayBirdActionMotionAtSpeed(self->display, variant, 1, self->animal->Sick(), IsBirdInFieldObstacles(self, room, position),
                rate);
    Vec start = *position;
    Vec target = self->launch.direction;
    PSVECScale(&target, &target, self->launch.distance);
    PSVECAdd(&start, &target, &target);
    self->collision.Move(&start, position, &start);
    MoveBird(self, &start);
    self->collision.Move(&target, &start, &target);
    SetAnimalPointTarget(&self->animal->movement, &target, self->room, position);
}

void UpdateBirdLandingWalk(Controller* self) {
    bool moved = AdvanceAnimalMovement(&self->animal->movement, true);
    Vec position = self->animal->movement.position;
    MoveBird(self, &position);
    self->direction = self->animal->movement.direction;
    if (!moved) {
        ResetAnimalMovement(&self->animal->movement);
        RedirectAnimalToFarm(&self->animal->movement);
        SetBirdState(self, 0);
        NotifyTarget(self, self->target);
        self->collision.enabled = 1;
    }
}

void FinishBirdLandingWalk(Controller* self) {
    if (self->animal->movement.arrived) {
        NotifyTarget(self, self->target);
        switch (self->previous) {
        case 9:
            SetBirdState(self, 3);
            break;
        case 8:
            SetBirdState(self, 2);
            break;
        default:
            SetBirdState(self, 5);
            break;
        }
        self->collision.enabled = 1;
    }
}

static inline void StartRequest(Controller* self, const AnimalEvent* event, s32 state) {
    self->previous = self->state;
    self->target = event->sender;
    SetBirdState(self, state);
}

static inline void StartPlacement(Controller* self, const AnimalEvent* event) {
    self->previous = self->state;
    self->target = event->sender;
    self->placementRequest = *static_cast<const Placement*>(event->data);
    SetBirdState(self, 20);
}

static inline void StartLaunch(Controller* self, const AnimalEvent* event, s32 state) {
    self->previous = self->state;
    self->target = event->sender;
    self->launch = *static_cast<const Launch*>(event->data);
    SetBirdState(self, state);
}

s32 HandleBirdInteractionEvent(Controller* self, const AnimalEvent* event) {
    switch (event->code) {
    case 1:
        if (event->field0C == 5) {
            SpawnAnimalMedicineEffect(self, self->room, &self->position, &self->direction);
            if (!TryTreatBird(self->animal)) {
                self->effect = 9;
            } else {
                self->effect = 6;
            }
            self->target = event->sender;
            self->previous = self->state;
            SetBirdState(self, 10);
            return 0;
        }
        return 2;
    case 4: {
        self->item = event->field0C;
        s32 id = self->item;
        const ItemInfo* item = itemTable;
        item = &itemTable[id];
        switch (GetAnimalItemReaction(&item, 6)) {
        case 4:
        default:
            return 2;
        case 0:
            if ((item->group & 2) && event->field0C == 2) {
                if (self->animal->handFed) {
                    self->effect = 3;
                    PlayAnimalSoundInCurrentRoom(0xCC, self->room, &self->position, 127, 0, 0, 60.0f);
                } else {
                    self->previous = self->state;
                    SetBirdState(self, 14);
                }
                self->target = event->sender;
                return 0;
            }
            return 2;
        case 1:
        case 2:
        case 3:
            if (self->animal->Sick()) {
                return 2;
            }
            self->previous = self->state;
            SetBirdState(self, 12);
            self->target = event->sender;
            return 0;
        }
    }
    case 12:
        StartRequest(self, event, 16);
        return 0;
    case 13:
        StartRequest(self, event, 18);
        return 0;
    case 16:
        StartPlacement(self, event);
        return 0;
    case 19:
        self->target = event->sender;
        if (self->state == 9 || self->state == 8) {
            SetBirdState(self, 33);
        } else {
            SetBirdState(self, 22);
        }
        return 0;
    case 17:
        StartRequest(self, event, 28);
        return 0;
    case 18:
        StartLaunch(self, event, 24);
        return 0;
    case 20:
        StartLaunch(self, event, 30);
        return 0;
    default:
        return 3;
    }
}

s32 HandleCarriedBirdRelease(Controller* self, const AnimalEvent* event) {
    switch (event->code) {
    case 20:
        StartLaunch(self, event, 30);
        return 0;
    case 16:
        StartPlacement(self, event);
        return 0;
    default:
        return 3;
    }
}
}
