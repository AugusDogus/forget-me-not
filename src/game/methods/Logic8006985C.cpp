#include "game/Field.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#endif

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

    ActionArgs(s32 kind, const PairData& data) : type(kind) {
        PairData local = data;
        pair = local.pair;
    }
};

enum ResidentActorId { NoActor = -1, LastActor = 64 };

extern "C" {
extern const PairData defaultResidentActionPair;
extern const PairData lbl_8034CCB8;
extern void* gEventManager;
bool IsResidentMotionFinishedOrHeld(Resident*);
ResidentSave* GetResidentSave(Resident*);
bool TryStartMatchingEvent(void*, s32, s32, s32);
void* ReplaceResidentAction(s32, void*, void*, void*);

#ifdef AWL_HOST
bool TryFinishResidentSequenceExit(ResidentSequenceExit* self, u32 flags) {
    Resident* actor = self->resident;
    if (flags & 0x600) self->state = -1;
    if (self->state != -1) {
        TryStartMatchingEvent(gEventManager, self->state, actor->id, GetResidentSave(actor)->location);
        self->state = -1;
        return false;
    }
    if (!self->done && !IsResidentMotionFinishedOrHeld(actor)) return false;
    PairData value = {};
    value.pair.first = self->leaving ? self->alternate : 1;
    value.pair.second = self->leaving ? self->finalStep : self->alternate;
    ActionArgs args(self->leaving ? 8 : 4, value);
    ReplaceResidentAction(self->leaving ? 29 : 10, actor->mainStorage, actor, &args);
    return true;
}
}
#else
struct ActionState {
    u8 header[8];
    Resident* actor;
    u8 mode;
    u8 first;
    u8 second;
    u8 force;
    s32 state;
};

static inline void StartSecond(ActionState* self) {
    PairData value = defaultResidentActionPair;
    value.pair.first = 1;
    value.pair.second = self->first;
    ActionArgs args(4, value);
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(10, resident + 0x1B8, resident, &args);
}

s32 TryFinishResidentSequenceExit(ActionState* self, u32 flags) {
    s32& state = self->state;
    if (flags & 0x600) {
        state = -1;
    }
    if (state == -1) {
        if (self->force || IsResidentMotionFinishedOrHeld(self->actor)) {
            if (self->mode) {
                PairData value = lbl_8034CCB8;
                value.pair.first = self->first;
                value.pair.second = self->second;
                ActionArgs args(8, value);
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(29, resident + 0x1B8, resident, &args);
            } else {
                StartSecond(self);
            }
            return 1;
        }
    } else if (state != -1) {
        s32 location = GetResidentSave(self->actor)->location;
        ResidentActorId id = static_cast<ResidentActorId>(self->actor->id);
        TryStartMatchingEvent(gEventManager, state, id, location);
        state = -1;
    }
    return 0;
}
}
#endif
