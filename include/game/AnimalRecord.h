#ifndef GAME_ANIMAL_RECORD_H
#define GAME_ANIMAL_RECORD_H

#include "game/AnimalMotionData.h"
#include "game/AnimalMovement.h"
#include "game/AnimalRecordBase.h"
#include "game/MapObject.h"
#include "game/State.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/EventInterpreter.h"
#include "game/FieldEvent.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

// The host must construct the actual virtual ActorId base and its list links.
typedef PositionedActor AnimalLocation;
typedef FieldEvent AnimalMessage;
#else
typedef StateEvent AnimalMessage;
// The animal vtables name these links separately from the field actor hierarchy.
struct AnimalEventListener {
    virtual ~AnimalEventListener();
    virtual s32 Dispatch(StateEvent*);
};

struct AnimalIdentity : AnimalEventListener {
    s32 id;
    s32 type;
    s32 group;

    AnimalIdentity() : id(-1), type(-1), group(-1) {}

    virtual ~AnimalIdentity();
    // This slot writes the interaction command and message.
    virtual void Check(StateEvent*);
};

template <int Slot> struct AnimalLink : ListNode<AnimalLink<Slot> >, virtual AnimalIdentity {
    s32 Move(s32 room, Vec* point);
    s32 Move(Vec* point);
};

struct AnimalLocation : AnimalLink<0>, AnimalLink<1>, AnimalLink<2> {
    IntrusiveList<AnimalLink<2> >* rooms;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    f32 rangeSquared;

    AnimalLocation(s32 id, s32 kind, s32 group);
    virtual ~AnimalLocation();
};
#endif

struct AnimalActor : AnimalLocation, ListNode<AnimalActor> {
    bool removed;
    bool hidden;
    bool disabled;

    AnimalActor(s32 id);
    virtual ~AnimalActor();
    virtual s32 CheckPosition(s32 room, Vec* point);

    u8 ShouldRemove() const { return removed || hidden || disabled; }
};

// The linked collision object reads position and heading from its owner.
struct AnimalBody : MapObjectBase {
    AnimalBody() : pose(NULL) {}
#ifdef AWL_HOST
    virtual ~AnimalBody();
    virtual s32 ContactActorId() const { return pose->id; }
#endif

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    AnimalLocation* pose;
};

#ifdef AWL_HOST
typedef SaveGame AnimalSave;
#else
struct AnimalSave : AnimalMotion::Save {
    Vec directions[LastAnimalId + 1];
    s32 rooms[LastAnimalId + 1];

    s32 Room(s32 id) const { return rooms[id]; }
    Vec* Direction(s32 id) { return &directions[id]; }

    void SaveDirection(s32 id, const Vec& direction) {
        directions[id] = direction;
    }
};
#endif

struct BirdData;
struct CompanionData;
struct Livestock;
struct ActorModel;
struct Skeleton;

#ifdef AWL_HOST
typedef SmallResidentSlot AnimalModel;
typedef Cast::Path AnimalRoute;
#else
struct AnimalRuntime {
    u8 field00[0x3EC];
    ActorModel* carriedModel;
    u8 field3F0[0x55B - 0x3F0];
    u8 modelChanged[LastAnimalId + 1];

    void ClearModelChange(AnimalId id) { modelChanged[id] = 0; }
};

struct AnimalModel {
    virtual void Reset();
    virtual void Update();
    virtual bool Display(const Vec*, const Vec*, Vec, Vec, f32);

    s32 id;
    s32 variant;
    bool active;
    Skeleton* skeleton;
    ActorModel* object;
    u8 field18[0x144];
    bool hidden;
};

struct AnimalRoute {
    AnimalRoute();
    virtual ~AnimalRoute();

    u8 field04[0x6C];
};
#endif

struct BirdMotion {
    Vec position;
    Vec velocity;
    Vec offset;
    f32 speed;
    bool active;
    s32 field2C;
    s32 field30;

    BirdMotion();
};

struct SmallAnimal : AnimalActor, TaskLinks {
    BirdData* data;
    s32 state;
    AnimalModel* model;
    AnimalBody collision;
    BirdMotion motion;
    s32 previous;
    u8 field14C[0x4C];
    bool paused;

    SmallAnimal(BirdData* animal);
    virtual ~SmallAnimal();
    virtual s32 CheckPosition(s32 room, Vec* point);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
#ifdef AWL_HOST
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
#else
    virtual s32 Dispatch(StateEvent*);
    virtual void Check(StateEvent*);
#endif
    static void operator delete(void* memory);
};

struct LargeAnimal : AnimalActor, TaskLinks {
    Livestock* data;
    s32 state;
    AnimalModel* model;
    AnimalBody collision;
    s32 previous;
    u8 field118[0x58];
    bool paused;
    AnimalRoute route;

    LargeAnimal(Livestock* animal);
    virtual ~LargeAnimal();
    virtual s32 CheckPosition(s32 room, Vec* point);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
#ifdef AWL_HOST
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
#else
    virtual s32 Dispatch(StateEvent*);
    virtual void Check(StateEvent*);
#endif
    static void operator delete(void* memory);
};

struct CompanionActor : AnimalActor, TaskLinks {
    CompanionData* data;
    s32 state;
    AnimalModel* model;
    AnimalBody collision;
    s32 previous;
    u8 field118[0x20];
    bool paused;
#ifdef AWL_HOST
    u8 field139[0x3F];

    explicit CompanionActor(CompanionData*);
#endif
    virtual ~CompanionActor();
#ifdef AWL_HOST
    virtual s32 CheckPosition(s32 room, Vec* point);
    virtual s32 EndUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
    static void operator delete(void* memory);
#endif

    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 LateUpdate(u32);
};

template <class Actor, class Tick = void (Actor::*)()> struct AnimalState {
    void (Actor::*enter)(s32);
    void (Actor::*update)();
    Tick tick;
    void (Actor::*end)();
    s32 (Actor::*event)(AnimalMessage*);
};

typedef AnimalState<CompanionActor, void (CompanionActor::*)(u32)> CompanionState;

struct AnimalActors;
struct ResidentSlots;
struct SceneController;

extern "C" {
extern AnimalActors* gAnimalActors;
#ifndef AWL_HOST
extern u8* gEventManager;
extern AnimalSave* gSaveGame;
extern AnimalRuntime* gRuntimeState;
#endif
extern ResidentSlots* gResidentManager;
extern SceneController* gSceneController;
extern AnimalState<SmallAnimal> birdStateTable[];
extern AnimalState<LargeAnimal> largeAnimalStateTable[];
extern CompanionState companionStateTable[];

s32 AllocateAnimalActorId(AnimalActors*, s32 animal);
void ReleaseAnimalActorId(AnimalActors*, s32 actor);
s32 HandleAnimalLifecycleEvent(AnimalActor*, AnimalMessage*, s32 id);
s32 HandleAnimalPlacementEvent(AnimalActor*, AnimalMessage*, s32 id);
bool IsActorControlledByEvent(void*, s32 id);
s32 PlayAnimalSoundInCurrentRoom(u16, s32, const Vec*, s32, s32, u32*, f32);

AnimalModel* GetAnimalModelSlot(ResidentSlots*, s32 id);
void LoadBirdModelSlot(AnimalModel*, s32 variant);
void LoadLivestockModelSlot(AnimalModel*, s32 actor, s32 kind, s32 option);
void RefreshLivestockModelTextures(AnimalModel*);
void SetLivestockModelTextureFrame(AnimalModel*, s32 kind, s32 frame);
f32 GetLivestockModelHeight(s32 kind);
f32 GetLivestockModelScale(s32 kind);
u8 IsGameTimeUnset(const GameTime*);
void SetBirdState(SmallAnimal*, s32);
void SetCompanionState(CompanionActor*, s32);
void SetLargeAnimalState(LargeAnimal*, s32);
void ResumeBirdMovementAnimation(SmallAnimal*);
void ResumeCompanionMovementAnimation(CompanionActor*);
void ResumeLargeAnimalWalkMotion(LargeAnimal*);
}

inline bool IsAnimalInEvent(const AnimalRecord* data) {
#ifdef AWL_HOST
    return IsActorControlledByEvent(&gEventManager->script, data->id);
#else
    return IsActorControlledByEvent(gEventManager + 0x60, data->id);
#endif
}

#endif
