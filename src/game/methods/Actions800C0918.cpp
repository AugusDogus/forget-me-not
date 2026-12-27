#include "game/BirdActions.h"
#include "game/BirdRecord.h"
#include "game/LivestockRecord.h"
#include "game/FieldActor.h"
#include "game/MapObject.h"
#include "game/State.h"

struct SmallAnimalModel;
struct LargeAnimalModel;

struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool stopped;
    s32 frame;
    s32 duration;
};

struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    u8 removed, hidden, disabled;
};

struct BirdActor : AnimalActor, TaskLinks {
    BirdData* data;
    s32 state;
    SmallAnimalModel* model;
    LinkedMapObject collision;
    ItemMotion motion;
    s32 previous;
    u8 field14C[8];
    s32 item;
};

struct LargeAnimal : AnimalActor, TaskLinks {
    Livestock* data;
    s32 state;
    LargeAnimalModel* model;
    LinkedMapObject collision;
    s32 previous;
};

extern "C" {
void AddGameTimeHours(GameTime*, u32);
void UnsetGameTime(GameTime*);
s32 SetActorPosition(ItemGroup59&, Vec*);
s32 SetActorLocation(ItemGroup59&, s32, Vec*);
void DrawActorDisplay(LargeAnimalModel*);
void SetBirdModelTextureFrame(SmallAnimalModel*, s32, s32);
void SetBirdState(BirdActor*, s32);
void DispatchBirdCommand(BirdActor*, s32);
void AdvanceBirdState(BirdActor*);
void PlayBirdAction(BirdActor*, const BirdActions::Action*);
s32 GetBirdStressMotionMode(const BirdData*);
void ChooseRestingBirdReaction(BirdData*, BirdActions::Action*);
void ApplyBirdItemReaction(BirdData*, BirdActions::Action*, s32);
void ApplyBirdRepeatInteraction(BirdData*, BirdActions::Action*);
void HandFeedBird(BirdData*);
s32 TrySelectBirdState3Command(BirdData*);
s32 TrySelectCarriedBirdCommand(BirdData*);
s32 TrySelectBirdState6Command(BirdData*);
void SetLargeAnimalState(LargeAnimal*, s32);
void DispatchLargeAnimalCommand(LargeAnimal*, s32);
void AdvanceLargeAnimalState(LargeAnimal*);
void PlayLargeAnimalAction(LargeAnimal*, const LivestockAction*);
u32 GetNextCattleGrowthKind(Livestock*);
void BrushLivestock(Livestock*, LivestockAction*);
void ApplyLivestockTalkReaction(Livestock*, LivestockAction*, u8, u8, u8);
void ApplyLivestockPetReaction(Livestock*, LivestockAction*, u8, u8, u8);
void UpdateCowMovementTargets(Livestock*, const Vec*, const Vec*, s32, s32, s32);
void ChooseInitialCowMovement(Livestock*, const Vec*, const Vec*, s32);
void ApplyPendingCowIllnessChange(Livestock*);
void SetCowResponseFromTable(Livestock*, LivestockAction*, s32);
s32 ChooseRestingCowActivity(Livestock*);
void StepItemMotionToGround(ItemMotion*);
void MoveMapObject(MapObjectBase*, Vec*, const Vec*, const Vec*);
extern s32 lbl_803476EC;
extern s32 lbl_80347710;
extern s32 lbl_80347714;
extern s32 lbl_80347758;
extern GameTime* gClockAlias;

u32 AdvanceCowGrowthStage(Livestock* cow) {
    u32 kind = GetNextCattleGrowthKind(cow);
    cow->kind = kind;
    return kind;
}

u8 IsCowCleanlinessLow(const Livestock* cow) {
    return cow->cleanliness.value <= lbl_803476EC;
}

s32 GetCowActorAffinity(const Livestock* cow, s32 actor) {
    switch (actor) {
    case 0:
        return cow->affection.value;
    case 1:
        return cow->affection.value;
    case 2:
        return 1300;
    case 3:
        return 600;
    case 4:
        return 1500;
    case 7:
        return 1300;
    default:
        return 0;
    }
}

void FinishCowNightRest(Livestock* cow) {
    UnsetGameTime(&cow->wakeTime);
    cow->petted = false;
    cow->brushed = false;
}

void RecordCowMilking(Livestock* cow) {
    cow->milked = true;
    cow->nextMilking = *gClockAlias;
    AddGameTimeHours(&cow->nextMilking, 6);
    ResetAnimalMovement(&cow->movement);
}

s32 PlanCowMovement(Livestock* cow, const Vec* position, const Vec* direction, s32 room, s32 mode,
                    s32 actor) {
    ChooseInitialCowMovement(cow, position, direction, room);
    UpdateCowMovementTargets(cow, position, direction, room, mode, actor);
    return 0;
}

s32 GetCowBrushDelayLimit(const Livestock* cow) {
    return 360 - lbl_80347710 * cow->trait.value / 10 + lbl_80347714 * cow->affection.value / 100;
}

s32 IsCowStaminaLow(const Livestock* cow) {
    return cow->stamina.value < lbl_80347758;
}

void ClearCowPregnancy(Livestock* cow) {
    UnsetGameTime(&cow->pregnancy);
    cow->notified = false;
    cow->naturalPregnancy = false;
    cow->orderedPregnancy = false;
}

void DispatchRestingBirdCommand(BirdActor* bird) {
    DispatchBirdCommand(bird, TrySelectBirdState3Command(bird->data));
}

void UpdateIdleBirdTexture(BirdActor* bird, StateEvent*) {
    BirdData* data = bird->data;
    s32 variant = data->variant;
    SetBirdModelTextureFrame(bird->model, variant, GetBirdStressMotionMode(data));
}

void DispatchIdleBirdCommand(BirdActor* bird) {
    DispatchBirdCommand(bird, TrySelectBirdState6Command(bird->data));
}

void UpdateCarriedBirdTexture(BirdActor* bird, StateEvent*) {
    BirdData* data = bird->data;
    s32 variant = data->variant;
    SetBirdModelTextureFrame(bird->model, variant, GetBirdStressMotionMode(data));
}

void DispatchRestingCarriedBirdCommand(BirdActor* bird) {
    DispatchBirdCommand(bird, TrySelectCarriedBirdCommand(bird->data));
}

void FinishBirdTreatment(BirdActor* bird) {
    SetBirdState(bird, bird->previous);
}

void PlayBirdItemReaction(BirdActor* bird, s32) {
    BirdActions::Action action;
    ApplyBirdItemReaction(bird->data, &action, bird->item);
    PlayBirdAction(bird, &action);
}

void StartBirdHandFeeding(BirdActor* bird, s32) {
    HandFeedBird(bird->data);
}

void PlayCarriedBirdInteraction(BirdActor* bird, s32) {
    BirdActions::Action action;
    ApplyBirdRepeatInteraction(bird->data, &action);
    PlayBirdAction(bird, &action);
}

void UpdateBirdLaunch(BirdActor* bird, StateEvent*) {
    StepItemMotionToGround(&bird->motion);
    SetActorPosition(*bird, &bird->motion.position);
}

void CheckBirdLanding(BirdActor* bird) {
    if (bird->motion.stopped) {
        AdvanceBirdState(bird);
    }
}

void PlayRestingBirdInteraction(BirdActor* bird, s32) {
    BirdActions::Action action;
    ChooseRestingBirdReaction(bird->data, &action);
    PlayBirdAction(bird, &action);
}

s32 DrawLargeAnimal(LargeAnimal* animal, u32) {
    DrawActorDisplay(animal->model);
    return 0;
}

s32 CheckLargeAnimalPosition(LargeAnimal* animal, s32 room, Vec* point) {
    if (animal->data->movement.Mode() == 11) {
        return 0;
    }
    s32 previousRoom;
    Vec* position = &animal->position;
    previousRoom = animal->room;
    SetActorLocation(*animal, room, position);
    MoveMapObject(&animal->collision, point, point, point);
    SetActorLocation(*animal, previousRoom, position);
    return 1;
}

void UpdateRestingCowIllness(LargeAnimal* animal, StateEvent*) {
    ApplyPendingCowIllnessChange(animal->data);
}

void TickCowRest(LargeAnimal* animal) {
    DispatchLargeAnimalCommand(animal, ChooseRestingCowActivity(animal->data));
}

void PlayCowMissingFeedReaction(LargeAnimal* animal, s32) {
    LivestockAction action;
    SetCowResponseFromTable(animal->data, &action, 4);
    PlayLargeAnimalAction(animal, &action);
}

void CheckGuidedCowExitArrival(LargeAnimal* animal) {
    if (animal->data->movement.arrived) {
        AdvanceLargeAnimalState(animal);
    }
}

void ResumeCowAfterMedicine(LargeAnimal* animal) {
    SetLargeAnimalState(animal, animal->previous);
}

void PlayCowTalkReaction(LargeAnimal* animal, s32) {
    LivestockAction action;
    ApplyLivestockTalkReaction(animal->data, &action, 0, 0, 0);
    PlayLargeAnimalAction(animal, &action);
}

void ResumeRestingCowAfterTalk(LargeAnimal* animal) {
    SetLargeAnimalState(animal, animal->previous);
}

void BeginCowPettingReaction(LargeAnimal* animal, s32) {
    LivestockAction action;
    ApplyLivestockPetReaction(animal->data, &action, 0, 0, 0);
    PlayLargeAnimalAction(animal, &action);
}

void BeginCowBrushReaction(LargeAnimal* animal, s32) {
    LivestockAction action;
    BrushLivestock(animal->data, &action);
    PlayLargeAnimalAction(animal, &action);
}
}
