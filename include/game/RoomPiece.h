#ifndef GAME_ROOM_PIECE_H
#define GAME_ROOM_PIECE_H

#include "dolphin/mtx.h"
#include "game/Task.h"

struct ActorModel;
struct GplInstance;

struct RoomPieceFlag : PackedValue {
    RoomPieceFlag(const PackedValue& bit) : PackedValue(bit) {}

#ifdef AWL_HOST
    virtual ~RoomPieceFlag() {}
#else
    virtual ~RoomPieceFlag();
#endif

    void Set() {
        value = 1;
    }

    void Clear() {
        value = 0;
    }
};

struct RoomPieceFlags : BitMask<1> {
#ifdef AWL_HOST
    RoomPieceFlag operator[](u32 index) { return RoomPieceFlag(PackedArray::operator[](index)); }
    bool Test(u32 bit) const { return Get(bit) != 0; }
#else
    RoomPieceFlag operator[](u32 index);
#endif
};

// Room pieces are the display tasks created by the main executable's RoomObjects list.
struct RoomPiece : Task, ListNode<RoomPiece> {
    enum Flag { Visible = 0, Shadow = 1, ApplyAlpha = 2, AdvanceAnimation = 5 };
#ifdef AWL_HOST
    explicit RoomPiece(s32 number);
    virtual ~RoomPiece();

    ActorModel* CurrentModel() { return models ? models[index] : NULL; }
#endif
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

#endif
