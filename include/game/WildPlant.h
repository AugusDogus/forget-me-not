#ifndef GAME_WILD_PLANT_H
#define GAME_WILD_PLANT_H

#include "dolphin/mtx.h"
#include "game/Memory.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/FieldActor.h"
#include "game/SaveGame.h"
#endif

struct GplInstance;
struct GplResource;
#ifdef AWL_HOST
typedef SavedFlag WildPlantData;
typedef SavedFlag WildPlantState;
typedef SaveGame FieldPlacementSave;
#else
struct PlantMessage;

struct WildPlantData {
    virtual ~WildPlantData();
    virtual void Serialize(void*);

    s8 regrowthDays;

    bool AdvanceRegrowth();
};

// The spawn and actor units name the same eight-byte save record differently.
struct WildPlantState : WildPlantData {};

struct FieldPlacementSave {
    u8 field00[0x29A6C];
    // TransferGameSaveSections serializes 64 records, independent of the actor ID range.
    WildPlantState plants[64];
    u8 field29C6C[0x29C78 - 0x29C6C];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};

extern "C" FieldPlacementSave* gSaveGame;

// The wild plant vtable uses Handle and Describe, and binds SetLocation through RoomLink.
struct EventTarget {
    virtual ~EventTarget();
    virtual s32 Handle(const PlantMessage&);
};

struct ActorId : EventTarget {
    s32 id;
    s32 type;
    s32 group;

    ActorId();
    virtual ~ActorId();
    virtual void Describe(void*);
};

template <s32 N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorId {};

struct RoomLink : ListNode<RoomLink>, virtual ActorId {
    IntrusiveList<RoomLink>* rooms;
    Vec position;
    Vec direction;
    s32 room;
    f32 cosine;
    f32 radiusSquared;

    s32 SetLocation(s32 room, Vec* position);
};

struct WildPlantPose : RoomLink {
    s32 SetPosition(const Vec* position);
};

struct PositionedActor : ActorLink<0>, ActorLink<1>, WildPlantPose {
    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};
#endif

struct WildPlant : PositionedActor, Task, ListNode<WildPlant> {
    WildPlant(s32 plantType, s32 actor, WildPlantData* data);
#ifndef AWL_HOST
    WildPlant(s32 plantType, s32 actor, WildPlantState* data);
#endif
    virtual ~WildPlant();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
#ifdef AWL_HOST
    virtual void GetTarget(TargetId*);
    virtual s32 Receive(ItemMessage*);
#else
    virtual void Describe(void*);
    virtual s32 Handle(const PlantMessage&);
#endif

    static void* operator new(size_t, const char* file, s32 line);
    static void operator delete(void* ptr);

    s32 plantType;
    GplInstance* model;
    MtxPtr matrix;
    WildPlantData* data;
    s32 state;
};

struct WildPlantManager;
extern WildPlantManager* gWildPlantManager;

struct WildPlantManager : IntrusiveList<WildPlant>,
                          Singleton<WildPlantManager, &gWildPlantManager>,
                          Task {
    static const s32 FirstId = 0x743;
    static const s32 Limit = 0x7A7;
    static const s32 ModelCount = 16;

    WildPlantManager();
    virtual ~WildPlantManager();
    virtual s32 BeginUpdate(u32 events);
    void Load();
    void Close();
    void Clear();
    GplInstance* Model(s32 index) const;
    void Spawn(s32 type, Mtx* transform, WildPlantState* data);
    void Populate(s32 season);

    s32 nextId;
    GplResource* resource;
    GplInstance* models[ModelCount];
};

#endif
