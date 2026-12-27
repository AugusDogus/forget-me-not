#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/ResidentBehavior.h"
#include "game/ResidentLocations.h"

struct ResidentTransition : ResidentTask {
    u32 timer, threshold, reset;
    bool restore;
};

extern "C" {
void ChangeResidentActivity(Resident*, s32);
s32 ChooseResidentDetour(const Resident*);
ResidentSave* GetResidentSave(Resident*);
bool HasResidentActionTimerExpired(ResidentSave*);
bool HasResidentActionMinimumElapsed(ResidentSave*);
s16 SetResidentLocation(ResidentSave*, s16);

s32 CheckResidentDetourProgress(ResidentTransition* self, u32 flags) {
    ResidentMode& mode = self->Mode();
    if (mode.Change(flags) || (flags & 0x800)) return 0;
    Resident* actor = self->resident;
    ResidentAction* action = GetActiveResidentAction(&mode);
    ResidentSave* save = GetResidentSave(actor);
    if (action->Test()) {
        if (action->Ready()) {
            ChangeResidentActivity(actor, 3);
        } else {
            const u32 type = residentLocations[save->location].type;
            const bool target = type == ResidentLocationData::ResidentTarget || type == ResidentLocationData::AnimalTarget;
            self->restore = false;
            ChangeResidentActivity(actor, target ? 4 : 5);
        }
    } else if (HasResidentActionTimerExpired(save)) {
        ChangeResidentActivity(actor, 3);
    } else if (HasResidentActionMinimumElapsed(save) && self->timer == self->threshold) {
        self->timer = self->reset;
        if (!(flags & 0x600) && action->Busy()) {
            const s32 location = ChooseResidentDetour(actor);
            if (location) {
                SetResidentLocation(save, location);
                self->restore = false;
                ChangeResidentActivity(actor, 6);
            }
        }
    }
    return 0;
}
}
#else
struct Class_802A8E9C {
    explicit Class_802A8E9C(s32 location);

    virtual ~Class_802A8E9C() {}

    const void* record;
};

struct ResidentTransition {
    u8 data[8];
    u8* resident;
    u32 timer;
    u32 threshold;
    u32 reset;
    bool restore;
};

extern "C" {
void ChangeResidentActivity(void*, s32);
s32 ChooseResidentDetour(void*);
ResidentSave* GetResidentSave(void*);
u8 TestActiveResidentAction(void*);
u8 IsActiveResidentActionReady(void*);
u8 IsActiveResidentActionBusy(void*);
bool HasResidentActionTimerExpired(ResidentSave*);
bool HasResidentActionMinimumElapsed(ResidentSave*);
s16 SetResidentLocation(ResidentSave*, s32);
u32 GetResidentLocationType(const Class_802A8E9C*);

s32 CheckResidentDetourProgress(ResidentTransition* self, u32 flags) {
    typedef Method0<4, 0x10, u8> Action;
    if (!Field<Action>(self->resident, 0x198).Invoke() && !(flags & 0x800)) {
        if (TestActiveResidentAction(self->resident + 0x198)) {
            if (IsActiveResidentActionReady(self->resident + 0x198)) {
                ChangeResidentActivity(self->resident, 3);
            } else {
                u32 type;
                {
                    ResidentSave* save = GetResidentSave(self->resident);
                    Class_802A8E9C location(save->location);
                    type = GetResidentLocationType(&location);
                }
                self->restore = false;
                bool first = type == 1 || type == 2;
                u8* resident = self->resident;
                s32 next = 5;
                if (first) {
                    next = 4;
                }
                ChangeResidentActivity(resident, next);
            }
        } else {
            ResidentSave* save = GetResidentSave(self->resident);
            if (HasResidentActionTimerExpired(save)) {
                ChangeResidentActivity(self->resident, 3);
            } else if (HasResidentActionMinimumElapsed(save) && self->timer == self->threshold) {
                if (!(flags & 0x600) && IsActiveResidentActionBusy(self->resident + 0x198)) {
                    s32 location = ChooseResidentDetour(self->resident);
                    if (location != 0) {
                        SetResidentLocation(save, location);
                        self->restore = false;
                        ChangeResidentActivity(self->resident, 6);
                    }
                }
                self->timer = self->reset;
            }
        }
    }
    return 0;
}
}
#endif
