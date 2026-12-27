#include "game/Field.h"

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

    explicit ActionArgs(RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }
};

extern "C" {
extern const PairData defaultActionTriplePair;
extern const u8 defaultActionTripleThird;
void* ReplaceResidentAction(s32, void*, void*, void*);

bool IsWaypointPathFinished(void*);

static inline void StartNext(u8* self) {
    ActionTriple value;
    value.data = defaultActionTriplePair;
    value.third = defaultActionTripleThird;
    value.data.pair.first = 0;
    value.data.pair.second = 0;
    value.third = 0;
    ActionArgs args(value);
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(13, resident + 0x1B8, resident, &args);
}

static inline void StartDefault(u8* self) {
    ActionArgs args;
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(14, resident + 0x1B8, resident, &args);
}

s32 TryFinishResidentWaypointWalk(u8* self) {
    if (Field<s32>(self, 0x20) == 1) {
        if (Field<u8>(self, 0xC) & 1) {
            ActionTriple value;
            value.data = defaultActionTriplePair;
            value.third = defaultActionTripleThird;
            value.data.pair.first = 0;
            value.data.pair.second = 1;
            value.third = 0;
            ActionArgs args(value);
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(13, resident + 0x1B8, resident, &args);
        } else {
            ActionArgs args;
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(15, resident + 0x1B8, resident, &args);
        }
        return 1;
    }
    if (IsWaypointPathFinished(self + 0x24) || Field<s32>(self, 0x20) == 2) {
        if (Field<u8>(self, 0xC) & 2) {
            ActionArgs args(Field<RoomActionData>(self, 0xC));
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(2, resident + 0x1B8, resident, &args);
        } else if (Field<s32>(self, 0x14) != -1) {
            ActionArgs args(Field<RoomActionData>(self, 0xC));
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(4, resident + 0x1B8, resident, &args);
        } else if (Field<u8>(self, 0xC) & 1) {
            StartNext(self);
        } else {
            StartDefault(self);
        }
        return 1;
    }
    return 0;
}
}
