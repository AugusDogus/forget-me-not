#include "game/Directions.h"
#include "game/Field.h"
#include "game/RoomActors.h"

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionArgs {
    s32 type;
    ActionPair pair;
    u8 remaining[18];

    ActionArgs() : type(0) {}

    explicit ActionArgs(const PairData& data) : type(8) {
        PairData local = data;
        pair = local.pair;
    }
};

struct ChangeEvent {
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

    ChangeEvent(s32 source, s32 kind, s32 id)
        : sender(source), type(kind), command(0), state(0), actor(id), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~ChangeEvent() {}
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
s32 FindResidentRoomPartner(Resident*, s32, s32);
bool IsResidentInView(Resident*);
s32 SendActorMessage(const ChangeEvent&);
s32 ResolveEventActorId(s32);

s32 TryStartResidentRoomPartnerInteraction(void* self) {
    if (Field<s32>(self, 0x10) == -1) {
        Field<s32>(self, 0x10) = FindResidentRoomPartner(Field<Resident*>(self, 8), Field<u8>(self, 0xD), -1);
        s32 target = Field<s32>(self, 0x10);
        if (target != -1) {
            if (target == 0) {
                PairData value = Field<PairData>(self, 0xC);
                ActionArgs args(value);
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(30, resident + 0x1B8, resident, &args);
                return 1;
            }
            void* source = Field<void*>(Field<Resident*>(self, 8), 0x14);
            s32 sender = Field<s32>(source, 4);
            SendActorMessage(ChangeEvent(sender, 26, ResolveEventActorId(target)));
            return 1;
        }
        if (Field<u8>(self, 0xD) && IsResidentInView(Field<Resident*>(self, 8))) {
            return 0;
        }
        ActionArgs args;
        ActionArgs* parameters = &args;
        s32 type = 14;
        u8* resident = Field<u8*>(self, 8);
        void* storage = resident + 0x1B8;
        if (Field<u8>(self, 0xC)) {
            type = 15;
        }
        ReplaceResidentAction(type, storage, resident, parameters);
        return 1;
    }
    return 0;
}
}
