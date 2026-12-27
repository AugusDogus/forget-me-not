#ifndef GAME_ROOM_OBJECTS_H
#define GAME_ROOM_OBJECTS_H

#include "game/ObjectTree.h"
#include "game/ResourceArchive.h"
#include "game/Task.h"

struct ActorModel;
struct AnimationBank;
struct GplInstance;
struct GplResource;
struct MapLighting;
struct RoomLighting;
struct Skeleton;

struct DoorList {
    DoorList() : tree(0), count(0) {}

    ObjectTreeData* tree;
    u32 count;
};

struct RoomActorState {
    virtual ~RoomActorState();
    s32 ids[3];
};

struct RoomActorLink {
    u8 data[0x10];
    virtual ~RoomActorLink();
};

struct RoomActor : RoomActorLink, virtual RoomActorState {
    u8 links[0x58];
};

struct RoomEntry : RoomActor, ListNode<RoomEntry>, Task {
    s32 BeginUpdate(u32 events);
};

struct RoomList : IntrusiveList<RoomEntry> {};

struct RoomActor39 : RoomActor, Task {
    RoomActor39();
    s32 BeginUpdate(u32 events);
    u8 data[0xA0];
};

struct RoomActor38 : RoomActor, Task {
    RoomActor38();
    s32 BeginUpdate(u32 events);
    u8 data[0x40];
};

struct RoomChapterTask : Task {
    RoomChapterTask();
    s32 BeginUpdate(u32 events);
    void SetChapter(u32 chapter);
    u8 data[0xC];
};

struct RoomGeometry : Task {
    RoomGeometry();
    s32 BeginUpdate(u32 events);
    u32 field4C;
};

struct RoomAnimation {
    Skeleton* skeleton;
    AnimationBank* animation;
};

// The room task owns the archive and the two lists of scene entries.
struct RoomObject : Task {
    RoomObject();
    virtual ~RoomObject();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    void Load(s32 room);

    ResourceArchive archive;
    ObjectTreeData* tree3;
    ObjectTreeData* tree4;
    ObjectTreeData* tree5;
    RoomGeometry* geometry;
    RoomLighting* roomEnv;
    MapLighting* mapEnv;
    GplResource* resource;
    GplInstance** instances;
    ActorModel** models;
    RoomAnimation* animations;
    RoomList entries;
    RoomList changes;
    RoomActor39* taskF4;
    RoomActor38* taskF8;
    RoomChapterTask* taskFC;
    bool enabled;
};

struct RoomArchive {
    const char* path;
    s32 firstPiece;
    s32 endPiece;
};

// The postfix iterator returns the old position, then advances to a leaf.
struct RoomObjectCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    RoomObjectCursor(ObjectTreeData* tree);
    ObjectNode* Current() const;
    void Pop();
    void Next();
    RoomObjectCursor operator++(int);

    void Push(ObjectNode* node) {
        ++depth;
        stack[depth].node = node;
        stack[depth].branch = 0;
    }
};

struct RoomPieceFlag : PackedValue {
    RoomPieceFlag(const PackedValue& bit) : PackedValue(bit) {}

    virtual ~RoomPieceFlag();

    void Set() {
        value = 1;
    }

    void Clear() {
        value = 0;
    }
};

struct RoomPieceFlags : BitMask<1> {
    RoomPieceFlag operator[](u32 index);
};

// Room pieces are the display tasks created by the main executable's RoomObjects list.
struct RoomPiece : Task, ListNode<RoomPiece> {
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    typedef const f32 (*ParentMatrix)[4];

    s32 id, index;
    ParentMatrix parent;
    Mtx matrix;
    GplInstance** geometry;
    ActorModel** models;
    u8 finished, alpha;
    Vec position, rotation, velocity, spin;
    RoomPieceFlags flags;
};

struct RoomPieces;
extern "C" RoomPieces* gRoomObjects;

struct RoomPieces : Singleton<RoomPieces, &gRoomObjects>, IntrusiveList<RoomPiece> {
    RoomPieces();
    virtual ~RoomPieces();
};

extern "C" {
extern const s32 lbl_1_rodata_1C70[22];

RoomPiece* FindRoomObjectById(RoomPieces*, s32);
const ObjectPoint* GetRoomObjectPoint(ObjectTreeData*, u32);
GplResource* GetRoomGplResource(const RoomObject*);
void PlaceRoomObjects(RoomObject*, s32);
void ReleaseRoomResources(RoomObject*);
}

#endif
