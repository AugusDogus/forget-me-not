#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/State.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/ResidentTarget.h"
typedef ResidentTargetTurn TargetTurn;
typedef TargetTurn::Turn TurnController;
#else
struct ScriptTask;
struct EventManager : Task {
    ScriptTask* Script() { return &Field<ScriptTask>(this, 0x60); }
};

struct ActionData {
    s32 mode;
    s32 variant;
    s32 values[2];
};

struct ActionTarget {
    s16 id;
    s8 flags;
    ActionData data;

    u32 Activation() const { return (flags >> 2) & 1; }
};

struct TurnController {
    virtual ~TurnController();
    Vec target;
    Vec direction;
    f32 step;
};

struct TargetTurn : ResidentAction {
    enum State { Idle, Retry, Prepared };

    ActionTarget target;
    ActionData saved;
    bool lookAt;
    bool settled;
    State state;
    TurnController turn;
};

#endif

extern "C" {
void SetResidentHeading(Resident*, const Vec&);
void UpdateResidentActionEffects(Resident*, u32, s32);
bool IsResidentLookAtSettled(const Resident*);
bool TryStartEventById(EventManager*, s32, s32, s32);
Vec* UpdateTurnDirection(TurnController*);
#ifdef AWL_HOST
void PauseScriptTask(ScriptTask*);
#else
ScriptTask* PauseScriptTask(ScriptTask*);
#endif
extern EventManager* gEventManager;

static inline bool StartTurnEvent(EventManager* manager, TargetTurn* self) {
#ifdef AWL_HOST
    return TryStartEventById(manager, 403, self->resident->id, (self->target.flags & 4) == 0);
#else
    return TryStartEventById(manager, 403, self->resident->id, self->target.Activation() ^ 1);
#endif
}

s32 UpdateResidentTargetTurn(TargetTurn* self, u32 events) {
    UpdateResidentActionEffects(self->resident, events, -1);
    if (self->state == TargetTurn::Retry) {
        EventManager* manager = gEventManager;
        if (StartTurnEvent(manager, self)) {
            self->state = TargetTurn::Prepared;
#ifdef AWL_HOST
            PauseScriptTask(&manager->script);
#else
            PauseScriptTask(manager->Script());
#endif
        }
    }
    if (!self->settled) {
        if (!self->lookAt) {
            SetResidentHeading(self->resident, *UpdateTurnDirection(&self->turn));
            self->settled = 0.0f == self->turn.step;
        } else {
            self->settled = IsResidentLookAtSettled(self->resident);
        }
    }
    return 0;
}

s32 HandleResidentTargetTurnEvent(TargetTurn* self, const StateEvent* event) {
    if (self->state == TargetTurn::Idle && event->kind == 0x1C) {
        EventManager* manager = gEventManager;
        if (StartTurnEvent(manager, self)) {
            self->state = TargetTurn::Prepared;
#ifdef AWL_HOST
            PauseScriptTask(&manager->script);
#else
            PauseScriptTask(manager->Script());
#endif
        } else {
            self->state = TargetTurn::Retry;
        }
        return 1;
    }
    return 3;
}
}
