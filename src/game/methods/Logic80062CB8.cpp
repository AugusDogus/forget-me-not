#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Virtual.h"

struct ResidentUpdate {
    u8 field00[8];
    Resident* resident;
    u32 value;
    u32 maximum;
    u32 minimum;

    Method0<4, 0xC, bool>& Status() const {
        return Field<Method0<4, 0xC, bool> >(resident, 0x198);
    }

    void Adjust(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else {
            if (static_cast<u32>(amount) <= maximum - value) {
                value += amount;
            } else {
                value = maximum;
            }
        }
    }
};

extern "C" {
extern s32 lbl_80346D54;
extern s32 lbl_80346D58;
ResidentSave* GetResidentSave(Resident*);
void TickResidentActionTimer(ResidentSave*);

s32 UpdateResidentRouteTimer(ResidentUpdate* self, u32 flags) {
    if (!self->Status().Invoke() && !(flags & 0x800)) {
        self->Adjust(lbl_80346D54);
    }
    return 0;
}

s32 UpdateResidentDetour(ResidentUpdate* self, u32 flags) {
    if (!self->Status().Invoke() && !(flags & 0x800)) {
        TickResidentActionTimer(GetResidentSave(self->resident));
        self->Adjust(lbl_80346D58);
    }
    return 0;
}

bool AdvanceActiveResidentAction(void*, s32);

s32 UpdateResidentTimedVisit(void* self, u32 flags) {
    Resident*& resident = Field<Resident*>(self, 8);
    typedef Method0<4, 0xC, bool> Status;
    if (!Field<Status>(resident, 0x198).Invoke() && !(flags & 0x800)) {
        TickResidentActionTimer(GetResidentSave(resident));
        if (Field<s32>(self, 0xC) == 1) {
            bool changed = AdvanceActiveResidentAction(&Field<Status>(resident, 0x198), 0);
            s32 state = 1;
            if (changed) {
                state = 2;
            }
            Field<s32>(self, 0xC) = state;
        }
    }
    return 0;
}

void* ConstructResidentTask(s32, void*, void*, s32);

void* ReplaceResidentTask(s32 kind, Method1<4, 8, void, s32>* state, void* actor) {
    state->Invoke(-1);
    return ConstructResidentTask(kind, state, actor, 0);
}
}
