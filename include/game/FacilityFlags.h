#ifndef GAME_FACILITY_FLAGS_H
#define GAME_FACILITY_FLAGS_H

#include "dolphin/mtx.h"
#include "game/PackedArray.h"

struct FacilityConfig {
    s32 kind;
    s32 initialState;
    s32 parameter;
};

// GetRoomPieceFlag returns a proxy whose base destructor writes the bit back.
// Some callers import its vtable under the name FacilityBit.
struct FacilityFlag : PackedValue {
#ifdef AWL_HOST
    // FacilityFlagStorage::Commit imports the vtable even in optimized builds.
    __attribute__((used))
#endif
    FacilityFlag(const PackedValue& other) : PackedValue(other) {}

    // Only the units that materialize this proxy define its inline destructor.
    virtual ~FacilityFlag();

    void operator=(u32 enabled) {
        value = enabled;
    }
};

struct FacilityBit : PackedValue {
    void Set() {
        value = 1;
    }
};

// Animation handlers that import the vtable directly use the explicit
// return slot and call the same base destructor in Commit.
struct FacilityFlagStorage {
    void* vtable;
    u32 bitOffset;
    u32 width;
    u32 byteCount;
    u8* data;
    u32 value;

    void Commit(u32 enabled);
};

struct SupplyMenu {
    virtual ~SupplyMenu();
    s32 selection;
};

struct ActorModel;
struct GplInstance;
struct MiniObjectFacility;
struct RoomPieces;

// The room object used by a facility and its associated displays.
#ifdef AWL_HOST
#include "game/RoomPiece.h"
typedef RoomPiece FacilityActor;
#else
struct FacilityActor {
    enum Flag {
        Visible = 0,
        Shadow = 1,
        ApplyAlpha = 2,
        AdvanceAnimation = 5
    };

    u8 data[0x60];
    s32 id, index;
    MtxPtr parent;
    Mtx matrix;
    GplInstance** geometry;
    ActorModel** models;
    u8 finished, alpha;
    Vec position, rotation, velocity, spin;
    PackedArray flags;
};
#endif

extern "C" {
extern const FacilityConfig facilityInteractionConfigs[];
extern RoomPieces* gRoomObjects;
extern const f32 lbl_1_rodata_1E80;
extern const u8 facilitySupplySlotOrder[];
extern const s32 facilityItemBoxChoices[4];
extern u8 lbl_1_data_DC0[];

void DestroyPackedValue(FacilityFlagStorage*, s32);
FacilityActor* FindRoomObjectById(RoomPieces*, s32);
void SetRoomObjectAnimationRate(FacilityActor*, f32 rate, u8 reset);

s32 PrepareFacilityDialogue(MiniObjectFacility*, s32 message);
s32 SendFacilityInteractionComplete(MiniObjectFacility*, s32 target);
s32 SendFacilityEvent(MiniObjectFacility*, s32 target, s32 kind);
s32 SendFacilityItemReply(MiniObjectFacility*, s32 target, s32 item);
}

inline void FacilityFlagStorage::Commit(u32 enabled) {
    value = enabled;
    vtable = lbl_1_data_DC0;
    DestroyPackedValue(this, 0);
}

#endif
