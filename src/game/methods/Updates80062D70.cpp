#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/GameTime.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentBehavior.h"
typedef FieldStateEvent ResidentCommand;
typedef ResidentMode ResidentActionState;
struct ResidentRouteTask : ResidentTask {
#else
struct ResidentCommand;

struct ResidentActionState {
    s32 type;
    virtual ~ResidentActionState();
    virtual bool Update() = 0;
    virtual bool Finish() = 0;
    Resident* resident;
};

struct ResidentRouteTask {
    u8 data[8];
    Resident* resident;
#endif
    u32 timer;
    u32 threshold;
    u32 reset;
};

static inline ResidentActionState& Action(Resident* resident) {
#ifdef AWL_HOST
    return *GetResidentBehavior(resident);
#else
    return Field<ResidentActionState>(resident, 0x198);
#endif
}

extern "C" {
u32 GetGameTimeChapter(const GameTime*);
s32 HandleResidentCommand(Resident*, const ResidentCommand*);
void ChangeResidentActivity(Resident*, s32);
void AdvanceResidentSchedule(Resident*, s32);
s32 ChooseUnscheduledResidentLocation(Resident*);
s32 ChooseResidentDetour(const Resident*);
ResidentSave* GetResidentSave(Resident*);
ResidentAction* GetResidentMainAction(Resident*);
ResidentAction* GetResidentPriorityAction(Resident*);
ResidentAction* GetResidentSecondaryAction(Resident*);
u8 TestActiveResidentAction(ResidentActionState*);
u8 IsActiveResidentActionReady(ResidentActionState*);
u8 IsActiveResidentActionBusy(ResidentActionState*);
#ifdef AWL_HOST
s16 SetResidentLocation(ResidentSave*, s16);
#else
s16 SetResidentLocation(ResidentSave*, s32);
#endif
s16 SetPreviousResidentLocation(ResidentSave*, s16);
extern GameTime* gClockAlias;

s32 CheckResidentRouteProgress(ResidentRouteTask* self, u32 events) {
#ifdef AWL_HOST
    if (!self->Mode().Change(events) && !(events & 0x800)) {
#else
    if (!Action(self->resident).Finish() && !(events & 0x800)) {
#endif
        if (TestActiveResidentAction(&Action(self->resident))) {
            if (IsActiveResidentActionReady(&Action(self->resident))) {
                AdvanceResidentSchedule(self->resident, ChooseUnscheduledResidentLocation(self->resident));
            } else {
                ChangeResidentActivity(self->resident, 2);
            }
        } else if (self->timer == self->threshold) {
            if (!(events & 0x600) && IsActiveResidentActionBusy(&Action(self->resident))) {
                ResidentSave* save = GetResidentSave(self->resident);
                s32 location = ChooseResidentDetour(self->resident);
                if (location != 0) {
                    SetPreviousResidentLocation(save, save->location);
                    SetResidentLocation(save, location);
                    ChangeResidentActivity(self->resident, 6);
#ifdef AWL_HOST
                    return 0;
#endif
                }
            }
            self->timer = self->reset;
        }
    }
    return 0;
}

s32 HandleResidentModeEvent(ResidentActionState* self, ResidentCommand* command) {
    s32 result = HandleResidentCommand(self->resident, command);
    ResidentAction* priority = GetResidentPriorityAction(self->resident);
    ResidentAction* secondary = GetResidentSecondaryAction(self->resident);
    ResidentAction* main = GetResidentMainAction(self->resident);
    if (result == 3 && priority->type != 0x11) {
        if (secondary->Finished()) {
            return main->Event(command);
        }
        return secondary->Event(command);
    }
    return result;
}

void QueryChildInteractionDialogueTarget(ResidentAction*, TargetId* target) {
    if (GetGameTimeChapter(gClockAlias) <= 1) {
        target->kind = 14;
        target->index = 5;
        return;
    }
    target->kind = 15;
    target->index = 10;
}
}
