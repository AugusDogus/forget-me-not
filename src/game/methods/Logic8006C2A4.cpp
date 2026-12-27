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

    explicit ActionArgs(const RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }
};

extern "C" {
extern const PairData defaultActionTriplePair;
extern const u8 defaultActionTripleThird;
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 TryFinishResidentRoomExit(void* self, u32 flags) {
    s32& state = Field<s32>(self, 0x20);
    if ((flags & 0x2100) && state != 0) {
        state = 4;
    }
    if (state == 4) {
        if (Field<u8>(self, 0x1C)) {
            ActionArgs args(Field<RoomActionData>(self, 0xC));
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(5, resident + 0x1B8, resident, &args);
        } else if (Field<u8>(self, 0xC) & 1) {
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
    return 0;
}
}
