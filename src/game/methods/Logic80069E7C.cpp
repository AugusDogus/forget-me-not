#include "game/RoomActors.h"
#include "game/ResidentAction.h"
#include "game/Field.h"

extern "C" {
void ReleaseResidentRouteSearchLock(Resident*);
void ClearPathNodeOffsetBlocks(void*);
}

#ifdef AWL_HOST
#include "game/ResidentRoute.h"
#else
struct Class_802A8EB4 {
    virtual ~Class_802A8EB4() {}

    const void* resource;
};

struct Class_802A8EA8 : Class_802A8EB4 {
    virtual ~Class_802A8EA8() {}

    s32 map;
};

struct Class_802A96C8 {
    virtual ~Class_802A96C8() {}

    u8 data[0x24];
};

struct Class_802A96D4 {
    virtual ~Class_802A96D4();
    u8 data[0x10];
};

struct Class_802A96E0 {
    virtual ~Class_802A96E0() {
        ClearPathNodeOffsetBlocks(this);
    }

    u8 data[0x10];
};

struct Class_802A96EC {
    virtual ~Class_802A96EC() {}

    u8 data[0x20];
    Class_802A96E0 first;
    Class_802A96D4 entries[3];
    Class_802A96E0 last;
};

struct Class_802A9690 : ResidentAction {
    virtual ~Class_802A9690();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Update();
    void Query(void* result);
    u8 data0C[0x2C];
    Class_802A8EA8 map;
    Class_802A96C8 state;
    Class_802A96EC path;
};
#endif

Class_802A9690::~Class_802A9690() {
    ReleaseResidentRouteSearchLock(resident);
}

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionTriple {
    PairData data;
    u8 third;
};

#ifndef AWL_HOST
struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

union RoomActionData {
    RoomAction action;
    u32 words[4];
};
#endif

struct ActionArgs {
    s32 type;

    struct Triple {
        ActionPair pair;
        u8 third;
    };

    union {
        RoomAction room;
        Triple triple;
        u8 bytes[20];
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTriple& data) : type(5) {
        ActionTriple local;
        local.data = data.data;
        local.third = data.third;
        triple.pair = local.data.pair;
        triple.third = local.third;
    }

    explicit ActionArgs(const RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }
};

extern "C" {
extern const PairData defaultActionTriplePair;
extern const u8 defaultActionTripleThird;
void* ReplaceResidentAction(s32, void*, void*, void*);
#ifdef AWL_HOST
bool TryFinishResidentRouteSearch(ResidentRoute* self, u32) {
    Resident* resident = self->resident;
    if (self->state == 4) {
        switch (self->next) {
#else
RoomActionData PrepareResidentPathAction(void*);

s32 TryFinishResidentRouteSearch(void* self) {
    if (Field<s32>(self, 0x1C) == 4) {
        switch (Field<s32>(self, 0x34)) {
#endif
        case 1: {
            ActionArgs args(PrepareResidentPathAction(self));
#ifdef AWL_HOST
            ReplaceResidentAction(3, resident->mainStorage, resident, &args);
#else
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(3, resident + 0x1B8, resident, &args);
#endif
            return 1;
        }
        case 2:
#ifdef AWL_HOST
            if (self->action.flags & 1) {
#else
            if (Field<u8>(self, 0xC) & 1) {
#endif
                ActionTriple value;
                value.data = defaultActionTriplePair;
                value.third = defaultActionTripleThird;
                value.data.pair.first = 0;
                value.data.pair.second = 1;
                value.third = 0;
                ActionArgs args(value);
#ifdef AWL_HOST
                ReplaceResidentAction(13, resident->mainStorage, resident, &args);
#else
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(13, resident + 0x1B8, resident, &args);
#endif
            } else {
                ActionArgs args;
#ifdef AWL_HOST
                ReplaceResidentAction(15, resident->mainStorage, resident, &args);
#else
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(15, resident + 0x1B8, resident, &args);
#endif
            }
            return 1;
        }
    }
    return 0;
}
}
