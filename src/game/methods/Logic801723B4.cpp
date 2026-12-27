#include "game/Directions.h"
#include "game/FishRecord.h"
#include "game/FishingMotion.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/Random.h"
#include "game/Rucksack.h"
#include "game/TaskCallbacks.inl"

static Vec fishingNorth = axisNorth;
static Vec fishingSouth = axisSouth;
static Vec fishingWest = axisWest;
static Vec fishingEast = axisEast;

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/FishingManager.h"
#include "game/SaveGame.h"

void FishingManager::Reset() {
    cast.position = origin;
    cast.fishIndex = 17;
    cast.species = 9;
    cast.area = 5;
    cast.rod = 0;
    cast.nibbles = cast.wait = 0;
    cast.nibbleTimer = cast.biteTimer = cast.reelTimer = 0;
}
#else
struct FishingView : OrbitCamera, Task {
    FishingView();
    virtual ~FishingView();
    virtual s32 BeginUpdate(u32 events);

    FishingViewMotion motion;
};

extern FishingManager* gFishingManager;

struct FishingManager : Task, Singleton<FishingManager, &gFishingManager> {
    FishingManager();
    virtual ~FishingManager();
    virtual s32 BeginUpdate(u32 events);

    FishingView* view;
    FishingTask* fish;
    FishingCatch cast;
    Vec direction;
    FishingCatch::State state;
    s32 timer;
    bool enabled;

    void Reset() {
        Vec start = {0.0f, 0.0f, 0.0f};
        cast.position = start;
        cast.fishIndex = 17;
        cast.species = 9;
        cast.area = 5;
        cast.rod = 0;
        cast.nibbles = 0;
        cast.wait = 0;
        cast.nibbleTimer = 0;
        cast.biteTimer = 0;
        cast.reelTimer = 0;
    }
};

struct FishingSave {
    u8 data[0x50];
    Rucksack rucksack;
    u8 beforeRod[0x11CC4 - 0x50 - sizeof(Rucksack)];
    s32 rod;
    u8 beforePosition[0x29C78 - 0x11CC8];
    Vec position;
    u8 data29C84[0x300];
    Vec direction;
};
#endif

static inline Vec InitialDirection() {
    Vec direction = {0.0f, 0.0f, 0.0f};
    return direction;
}

extern "C" {
#ifndef AWL_HOST
extern FishingSave* gSaveGame;
#endif
void DisableFishingManager(FishingManager*);
void DeleteFishingView(FishingManager*);
bool UpdateFishingCast(FishingManager*);
bool UpdateFishingWait(FishingManager*);
bool UpdateFishingReel(FishingManager*);
}

FishingManager::FishingManager()
    : Singleton<FishingManager, &gFishingManager>(this), view(0), fish(0),
      direction(InitialDirection()), state(FishingCatch::Idle), timer(0), enabled(false) {
    Reset();
}

FishingManager::~FishingManager() {
    DisableFishingManager(this);
}

s32 FishingManager::BeginUpdate(u32 events) {
    if (!enabled) {
        return 0;
    }
    bool moved = false;
    switch (state) {
    case FishingCatch::Idle:
        break;
    case FishingCatch::Casting:
        UpdateFishingCast(this);
        break;
    case FishingCatch::Waiting:
        UpdateFishingWait(this);
        moved = true;
        break;
    case FishingCatch::Reeling:
        UpdateFishingReel(this);
        moved = true;
        break;
    case FishingCatch::Done:
        break;
    }
    if (moved) {
        cast.position = fish->Position();
    }
    return 0;
}

extern "C" {
void EnableFishingManager(FishingManager* manager) {
    CreateFishingActor(manager);
    manager->Reset();
#ifdef AWL_HOST
    manager->cast.rod = gSaveGame->player.item;
#else
    manager->cast.rod = gSaveGame->rod;
#endif
    manager->state = FishingCatch::Idle;
    manager->enabled = true;
}

void DisableFishingManager(FishingManager* manager) {
    DeleteFishingActor(manager);
    DeleteFishingView(manager);
    manager->Reset();
    manager->state = FishingCatch::Idle;
    manager->enabled = false;
}

void DeleteFishingActor(FishingManager* manager) {
    if (manager->fish) {
        delete manager->fish;
        manager->fish = 0;
    }
}

void DeleteFishingView(FishingManager* manager) {
    if (manager->view) {
        delete manager->view;
        manager->view = 0;
    }
}

void PrepareFishingCast(FishingManager* manager) {
#ifdef AWL_HOST
    CalculateFishingCastPoint(manager, &manager->cast.position, &gSaveGame->positions[0],
                              &gSaveGame->directions[0]);
    gMapWorld->ClampFishingPoint(&manager->cast.position, &manager->cast.position);
    manager->direction = gSaveGame->directions[0];
#else
    CalculateFishingCastPoint(manager, &manager->cast.position, &gSaveGame->position, &gSaveGame->direction);
    gMapWorld->ClampFishingPoint(&manager->cast.position, &manager->cast.position);
    manager->direction = gSaveGame->direction;
#endif
    if (manager->view) {
        DeleteFishingView(manager);
    }
#ifdef AWL_HOST
    manager->view = new ("FishingManager.cpp", 225) FocusView;
#else
    manager->view = new ("FishingManager.cpp", 225) FishingView;
#endif
    gTasks->Register(manager->view, 0x3002);
    SetFishingCastView(manager);
    manager->timer = 0;
}
}

#ifdef AWL_HOST
struct FishingEvent : FieldEvent {
    FishingEvent(s32 actor, s32 action) : FieldEvent(actor, 0x31, 0x7B6) { data = action; }
};
#else
struct FishingEvent {
    s32 sender;
    s32 type;
    s32 command;
    s32 state;
    s32 actor;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    FishingEvent(s32 actorId, s32 action)
        : sender(0x7B6), type(0x31), command(action), state(0), actor(actorId), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~FishingEvent() {}
};
#endif

extern "C" {
extern u8* gDialogTask;
extern u32 padCopyStatus[];
extern s32 lbl_80348950;
extern s32 lbl_80348954;
extern s32 lbl_80348958;
extern s32 lbl_8034895C;
extern const s16 lbl_8034B9B4;
extern const s16 lbl_8034B9B6;
f64 atan2(f64, f64);
f64 sin(f64);
s32 SendActorMessage(const FishingEvent&);
#ifdef AWL_HOST
void AdjustFishingCameraYaw(FocusView*, f32);
#else
void AdjustFishingCameraYaw(FishingView*, f32);
#endif
f32 GetFishingCastDistance();
bool BeginFishNibble(FishingManager*);
bool BeginFishBite(FishingManager*);
bool RollFishHookChance(FishingManager*);
bool SignalFishHooked(FishingManager*);
bool SignalFishMissed(FishingManager*);
s32 SignalFishingReelComplete(FishingManager*);
s32 PlayRumblePattern(s32);
void* SetDialogueArgument(u8*, s32, s32);
bool TryOpenDialogueWindow(u8*, s32, s32, u32, s32, s32, u8, void (*)(u32));

static inline void AdjustView(FishingManager* manager) {
    u32 buttons = padCopyStatus[3];
    if (buttons & 0x40000) {
        AdjustFishingCameraYaw(manager->view, -0.25f);
    }
    if (buttons & 0x80000) {
        AdjustFishingCameraYaw(manager->view, 0.25f);
    }
}

static inline void SetArea(FishingManager* manager) {
    MapWorld* world = gMapWorld;
    world->WaterHeight(&manager->cast.position);
    manager->cast.area = world->FishingArea(&manager->cast.position);
}

static inline void SelectFish(FishingManager* manager) {
    ChooseFishForArea(manager);
    manager->cast.nibbles = 0;
    manager->cast.nibbleTimer = 0;
    manager->cast.biteTimer = 0;
    const FishRecord* fish = GetFishRecord(manager->cast.fishIndex);
    const s16 minimum = fish->minWait;
    manager->cast.wait = minimum + NextRandom() % (fish->maxWait - minimum + 1);
}

void HideFishingActor(FishingManager*) {
    SendActorMessage(FishingEvent(0x42, 9));
}

bool UpdateFishingCast(FishingManager* manager) {
    manager->timer++;
    if (manager->timer == 25) {
        SendActorMessage(FishingEvent(0x42, 1));
    }
#ifdef AWL_HOST
    if (manager->fish->motion.onWater) {
#else
    if (manager->fish->onWater) {
#endif
        ResolveFishingCast(manager);
    }
    return true;
}

bool UpdateFishingWait(FishingManager* manager) {
    FishingCatch& cast = manager->cast;
    AdjustView(manager);

    const FishRecord* fish = GetFishRecord(cast.fishIndex);
    if (cast.wait <= 0) {
        if (cast.nibbles > 0) {
            cast.nibbleTimer--;
            if (cast.nibbleTimer <= 0) {
                cast.nibbles--;
                if (cast.nibbles <= 0) {
#ifdef AWL_HOST
                    if (gSaveGame->rucksack.CanChange(gSaveGame->player.item, 1)) {
#else
                    if (gSaveGame->rucksack.CanChange(gSaveGame->rod, 1)) {
#endif
                        BeginFishBite(manager);
                    }
                } else {
                    BeginFishNibble(manager);
                }
            }
        } else {
            cast.biteTimer--;
            if (cast.biteTimer <= 0) {
                SelectFish(manager);
            }
        }
    } else {
        cast.wait--;
        if (cast.wait == 0) {
            s32 minimum = fish->minNibbles;
            cast.nibbles = minimum + NextRandom() % (fish->maxNibbles - minimum + 1);
            BeginFishNibble(manager);
        }
    }
    return true;
}

bool TryHookFish(FishingManager* manager) {
    if (manager->cast.wait <= 0 && manager->cast.biteTimer > 0 && RollFishHookChance(manager)) {
        SignalFishHooked(manager);
        return true;
    }
    SignalFishMissed(manager);
    return false;
}

bool UpdateFishingReel(FishingManager* manager) {
    FishingCatch& cast = manager->cast;
    cast.reelTimer--;
    if (cast.reelTimer % 15 == 0) {
        PlayRumblePattern(2);
    }
    if (cast.reelTimer <= 0) {
        SignalFishingReelComplete(manager);
        manager->state = FishingCatch::Done;
    }
    return true;
}

s32 SignalFishingReelComplete(FishingManager*) {
    SendActorMessage(FishingEvent(0x42, 7));
    SendActorMessage(FishingEvent(1, 0xE8));
    return 0;
}

static inline Vec CastOffset() {
    Vec forward = {0.0f, 0.0f, 0.0f};
    forward.z = GetFishingCastDistance();
    return forward;
}

void CalculateFishingCastPoint(FishingManager*, Vec* result, const Vec* start, const Vec* direction) {
    Mtx rotation;
    Vec offset = CastOffset();
    PSMTXRotRad(rotation, 'y', atan2(direction->x, direction->z));
    PSMTXMultVec(rotation, &offset, &offset);
    PSVECAdd(start, &offset, result);
}

bool BeginFishingWait(FishingManager* manager) {
    SetArea(manager);
    SendActorMessage(FishingEvent(1, 0xE5));
    PlayRumblePattern(2);
    manager->state = FishingCatch::Waiting;
    SelectFish(manager);
    return true;
}

bool RejectFishingCast(FishingManager* manager) {
    SendActorMessage(FishingEvent(1, 0xE4));
    manager->state = FishingCatch::Idle;
    return true;
}

static inline s32 PickRange(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

s32 RollFishSpecies(FishingManager*, s32 area) {
    s32 roll = PickRange(lbl_80348950, lbl_80348954);
    s32 total = 0;
    for (s32 species = 0; species < 8; ++species) {
        const s16 weight = GetFishSpeciesWeights(species)[area];
        if (weight > 0) {
            total += weight;
            if (total >= roll) {
                return species;
            }
        }
    }
    return 9;
}

s32 RollFishSize(FishingManager*, s32 species) {
    s32 result;
    s32 small = species * 2;
    const FishRecord* first = GetFishRecord(small);
    result = small + 1;
    const FishRecord* second = GetFishRecord(result);
    s32 threshold = 100 / (first->weight + second->weight);
    s32 roll = PickRange(lbl_80348958, lbl_8034895C);
    if (threshold >= roll) {
        result = small;
    }
    return result;
}

bool BeginFishNibble(FishingManager* manager) {
    s32 minimum = lbl_8034B9B4;
    manager->cast.nibbleTimer = minimum + NextRandom() % (lbl_8034B9B6 - minimum + 1);
    SendActorMessage(FishingEvent(0x42, 4));
    PlayRumblePattern(2);
    return true;
}

bool BeginFishBite(FishingManager* manager) {
    manager->cast.biteTimer = 60;
    SendActorMessage(FishingEvent(0x42, 5));
    PlayRumblePattern(3);
    return true;
}

bool RollFishHookChance(FishingManager* manager) {
    const f32 radiansPerFrame = 3.14159265f / 60.0f;
    f32 chance = sin(radiansPerFrame * manager->cast.biteTimer);
    s32 range = 100;
    if (manager->cast.rod == 0x4F3) {
        range = 70;
    }
    s32 roll = NextRandom() % range + 1;
    return (s32)(100.0f * chance) >= roll;
}

bool SignalFishHooked(FishingManager*) {
    SendActorMessage(FishingEvent(0x42, 6));
    return true;
}

bool SignalFishMissed(FishingManager*) {
    SendActorMessage(FishingEvent(0x42, 8));
    return true;
}

void ShowFishingCatchMessage(FishingManager* manager) {
    u8* messages = gDialogTask;
    SetDialogueArgument(messages, 0, GetFishRecord(manager->cast.fishIndex)->item);
    TryOpenDialogueWindow(messages, 1, 0x33, 0xE1, -1, 0x70, 0, 0);
}

s32 GetFishingCatchItem(FishingManager* manager) {
    return GetFishRecord(manager->cast.fishIndex)->item;
}
}

#ifdef AWL_HOST
#include "sdk/world.h"

bool AwlFishingManagerEnabled() {
    return gFishingManager->enabled;
}

Task* AwlCreateFishingManager() {
    return new ("SceneWorldMap.cpp", 107) FishingManager;
}
#endif
