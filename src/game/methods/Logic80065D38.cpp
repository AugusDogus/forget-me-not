#include "game/ResidentDirections.inl"
#include "game/ResidentAction.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Random.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/ResidentTarget.h"
#include <new>

extern "C" {
s32 SendActorMessage(FieldEvent*);
bool IsActorNearResident(const Resident*, s32);
s32 ResolveEventActorId(s32);

ResidentAction* ConstructResidentTargetAction(s32 type, void* storage, Resident* actor,
                                               const ResidentTarget& target) {
    switch (type) {
    case 6: return new (storage) ResidentTargetCheck(actor, target);
    case 7: return new (storage) ResidentTargetTurn(actor, target);
    case 8: return new (storage) ResidentTargetAction(actor, target);
    case 9: return new (storage) ResidentTargetScript(actor, target);
    default: return NULL;
    }
}

bool TryStartResidentTargetInteraction(ResidentTargetCheck* self, u32) {
    if (self->state != ResidentTargetCheck::Pending) return false;
    Resident* actor = self->resident;
    const s32 id = self->target.id;
    if (!IsActorNearResident(actor, id)) {
        self->state = ResidentTargetCheck::Rejected;
        return false;
    }
    self->state = ResidentTargetCheck::Accepted;
    if (id == 0 || RoomActors::Slot(id) != 0) {
        FieldEvent event(ResolveEventActorId(id), 6, actor->ActorId::id);
        if (SendActorMessage(&event) != 0) self->state = ResidentTargetCheck::Rejected;
    }
    return true;
}
}
#else
struct Class_802971C8 {
    s32 owner;
    s32 type;
    s32 field08;
    s32 field0C;
    s32 id;
    s32 field14;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 amount;

    virtual ~Class_802971C8() {}

    Class_802971C8(s32 actor, s32 target, s32 kind, s32 flags)
        : owner(actor), type(kind), field08(flags), field0C(0), id(target), field14(-1),
          field18(-1), field1C(0), position(origin), amount(0.0f) {}
};

extern "C" {
s32 SendActorMessage(const Class_802971C8&);
bool IsActorNearResident(void*, s32);
s32 ResolveEventActorId(s32);

s32 TryStartResidentTargetInteraction(void* self) {
    s32& state = Field<s32>(self, 0x20);
    if (state == 0) {
        s32 id = Field<s16>(self, 0xC);
        if (IsActorNearResident(Field<void*>(self, 8), id)) {
            state = 1;
            if (id == 0 || RoomActors::Slot(id) != 0) {
                s32 actor = Field<s32>(Field<void*>(Field<void*>(self, 8), 0x14), 4);
                if (SendActorMessage(Class_802971C8(actor, ResolveEventActorId(id), 6, 0)) != 0) {
                    state = 2;
                }
            }
            return 1;
        }
        state = 2;
    }
    return 0;
}
}

struct ActionData {
    s32 mode;
    s32 variant;
    s32 values[2];
};

struct ActionTarget {
    s16 id;
    u8 flags;
    ActionData data;
};

union ActionTargetData {
    ActionTarget target;
    u32 words[5];
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;

    union {
        ActionTargetData data;
        ActionEntry entry;
    };

    explicit ActionArgs(const ActionEntryData& value) : type(9) {
        ActionEntryData local = value;
        entry = local.entry;
    }
};

struct ResidentFlags {
    ResidentFlags(const ResidentFlags&);
    u32 value;
};

extern "C" {
extern u8* gSaveGame;
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
bool IsChildActionCounterActive(const RoomActors*);
void StartResidentLookAt(Resident*, s32);
void EndResidentLookAt(Resident*);
void PlayResidentStateMotion(Resident*, s32, s32);
ResidentFlags GetResidentMotionFlags(Resident*);
s32 GetResidentMovementResponse(ResidentFlags*, s32);
bool CanMoveDuringResidentMotion(const ResidentFlags&);
bool IsResidentMoodLow(Resident*);
bool IsResidentMoodHigh(Resident*);
}

struct Class_802A00C8 {
    virtual ~Class_802A00C8() {}

    Vec start;
    Vec end;
    f32 distance;

    Class_802A00C8() : start(unitZ), end(unitZ), distance(0.0f) {
        BeginTurnTowardPoint(this, &unitZ, &origin, &unitZ);
    }
};

struct Class_802A9918 : ResidentAction {
    virtual ~Class_802A9918();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);

    ActionTargetData target;
    ActionData saved;
    bool moved;
    bool blocked;

    enum ActionState { Idle = 0, Prepared = 2 };

    ActionState state;
    Class_802A00C8 path;

    Class_802A9918(Resident* actor, const ActionArgs& args);

    ActionState InitialState() const {
        if (target.target.id == 0) {
            return Idle;
        }
        return Prepared;
    }

    void InitPath(u8* save) {
        EndResidentLookAt(resident);
        BeginTurnTowardPoint(&path, &Field<Vec>(save + target.target.id * sizeof(Vec), 0x29C78),
                    &Field<Vec>(resident, 0x4C), &Field<Vec>(resident, 0x58));
    }
};

Class_802A9918::Class_802A9918(Resident* actor, const ActionArgs& args)
    : ResidentAction(7, actor), target(args.data), saved(Field<ActionData>(actor, 0x120)),
      moved(false), blocked(false), state(InitialState()) {
    u8* save = gSaveGame;
    bool active = false;
    if (target.target.flags & 4) {
        s32 id = resident->id;
        const RoomActors* actors;
        bool handled = false;
        if (id == 1) {
            s32 destination = target.target.id;
            if (destination == 0) {
                actors = roomActors;
                if (IsChildActionCounterActive(actors) || actors->Blocked(1)) {
                    blocked = true;
                    active = true;
                    handled = true;
                } else if (actors->FirstMode7() || actors->FirstMode8()) {
                    blocked = true;
                    active = true;
                    handled = true;
                }
            } else if (target.target.flags & 8) {
                StartResidentLookAt(resident, destination);
                moved = true;
                active = true;
                handled = true;
            }
        }
        if (!handled) {
            ResidentFlags flags(GetResidentMotionFlags(resident));
            s32 mode = 2;
            if (id != 1) {
                if (IsResidentMoodLow(resident)) {
                    mode = 0;
                } else if (IsResidentMoodHigh(resident)) {
                    mode = 2;
                } else {
                    mode = 1;
                }
            }
            s32 action = GetResidentMovementResponse(&flags, mode);
            if (action == 0) {
                InitPath(save);
            } else if (action == 1) {
                PlayResidentStateMotion(resident, 0, 0);
                InitPath(save);
            } else if (action == 2) {
                StartResidentLookAt(resident, target.target.id);
                moved = true;
                active = true;
            } else {
                blocked = true;
                active = true;
            }
        }
    } else {
        if (CanMoveDuringResidentMotion(ResidentFlags(GetResidentMotionFlags(resident)))) {
            StartResidentLookAt(resident, target.target.id);
            moved = true;
            active = true;
        } else {
            PlayResidentStateMotion(resident, 0, 0);
            InitPath(save);
        }
    }
    Field<PriorityMask>(resident, 0x15C)[1].value = active ? 1 : 0;
}

#endif

#ifdef AWL_HOST
extern "C" {
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
bool IsChildActionCounterActive(const RoomActors*);
void StartResidentLookAt(Resident*, s32);
void EndResidentLookAt(Resident*);
void PlayResidentStateMotion(Resident*, s32, s32);
void GetResidentMotionFlags(s32*, Resident*);
s32 GetResidentMovementResponse(const s32*, s32);
u8 CanMoveDuringResidentMotion(const s32*);
bool IsResidentMoodLow(Resident*);
bool IsResidentMoodHigh(Resident*);
}

Class_802A9918::Class_802A9918(Resident* actor, const ResidentTarget& value)
    : ResidentAction(7, actor), target(value), saved(*actor), lookAt(false), settled(false),
      state(target.id == 0 ? Idle : Prepared), turn() {
    const bool activate = (target.flags & 4) != 0;
    const bool child = actor->id == 1;
    if (activate && child && target.id == 0 &&
        (IsChildActionCounterActive(roomActors) || roomActors->Blocked(1) ||
         roomActors->FirstMode7() || roomActors->FirstMode8())) {
        settled = true;
    } else if (activate && child && target.id != 0 && (target.flags & 8)) {
        lookAt = true;
    } else {
        s32 motion = 0;
        GetResidentMotionFlags(&motion, actor);
        if (activate) {
            const s32 mood = child ? 2 : IsResidentMoodLow(actor) ? 0 : IsResidentMoodHigh(actor) ? 2 : 1;
            const s32 response = GetResidentMovementResponse(&motion, mood);
            if (response == 1) PlayResidentStateMotion(actor, 0, 0);
            lookAt = response == 2;
            settled = response < 0 || response > 2;
        } else {
            lookAt = CanMoveDuringResidentMotion(&motion) != 0;
            if (!lookAt) PlayResidentStateMotion(actor, 0, 0);
        }
    }
    if (lookAt) {
        StartResidentLookAt(actor, target.id);
    } else if (!settled) {
        EndResidentLookAt(actor);
        BeginTurnTowardPoint(&turn, &gSaveGame->positions[target.id], &actor->position, &actor->direction);
    }
    actor->flags[1].value = lookAt || settled;
}
#endif

Class_802A9918::~Class_802A9918() {}

#ifdef AWL_HOST
void ResidentCounter::Add(s32 amount) {
    if (amount < 0) {
        const u32 delta = 0U - static_cast<u32>(amount);
        value = delta > value - minimum ? minimum : value - delta;
    } else {
        const u32 delta = static_cast<u32>(amount);
        value = delta > maximum - value ? maximum : value + delta;
    }
}

Class_802A98BC::~Class_802A98BC() {
    gRuntimeState->field578 = -1;
    resident->flags[1].value = 0;
    EndResidentLookAt(resident);
}
#else
extern "C" {
extern void* gRuntimeState;
}

struct ActionCounter {
    u32 value;
    u32 maximum;
    u32 minimum;

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else {
            if (amount <= maximum - value) {
                value += amount;
            } else {
                value = maximum;
            }
        }
    }
};

struct Class_802A98BC : ResidentAction {
    virtual ~Class_802A98BC();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    bool Advance(bool option);
    s32 Event(void* event);
    void Query(void* result);
    bool ChangeAction(u32 flags);

    ActionTargetData target;
    ActionCounter first;
    ActionCounter second;
    u32 mode;
    u32 selected;
    bool active;
};

Class_802A98BC::~Class_802A98BC() {
    s32& destination = Field<s32>(gRuntimeState, 0x578);
    if (destination != -1) {
        destination = -1;
    }
    Field<PriorityMask>(resident, 0x15C)[1].value = 0;
    EndResidentLookAt(resident);
}

#endif

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

extern "C" {
bool CanPlayResidentSpeechMotion(void*);
u32 ReadFirstResidentTraitScore(const Class_802A8E0C*);
bool TryStartWeightedResidentTargetAction(void*);
void ActivateResidentTargetAction(void*);
void DeactivateResidentTargetAction(void*);
extern u32 lbl_80346DA8, lbl_80346DAC, lbl_80346DB0, lbl_80346DB4;
}

static inline u32 RandomRange(u32 start, const u32& end) {
    return start + NextRandom() % (end - start + 1);
}

static inline bool TestProfile(s32 id) {
    Class_802A8E0C profile(id);
    u32 roll = RandomRange(lbl_80346DA8, lbl_80346DAC);
    return roll >= 100 - ReadFirstResidentTraitScore(&profile);
}

bool Class_802A98BC::Interrupt(u32) {
    if (second.value == second.maximum) {
        second.value = second.minimum;
        if (!active && CanPlayResidentSpeechMotion(resident) && TestProfile(resident->id) &&
            TryStartWeightedResidentTargetAction(this)) {
            return true;
        }
#ifdef AWL_HOST
        s32 id = target.id;
#else
        s32 id = target.target.id;
#endif
        s32 chance = 70;
        if (RoomActors::Slot(id) != 0) {
#ifdef AWL_HOST
            FieldEvent event(ResolveEventActorId(id), 28, resident->ActorId::id);
            event.data = 0x10000000;
            if (SendActorMessage(&event) == 1) {
#else
            s32 actor = Field<s32>(Field<void*>(resident, 0x14), 4);
            if (SendActorMessage(Class_802971C8(actor, ResolveEventActorId(id), 28, 0x10000000)) == 1) {
#endif
                chance = 30;
            }
        }
        if (chance > static_cast<s32>(RandomRange(lbl_80346DB0, lbl_80346DB4))) {
            ActivateResidentTargetAction(this);
        } else {
            DeactivateResidentTargetAction(this);
        }
        return true;
    }
    return false;
}

extern "C" {
#ifdef AWL_HOST
bool HandleResidentSequenceExitOverride(ResidentAction*, u32);
#else
void* ReplaceResidentAction(s32, void*, void*, void*);

extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
#endif
extern s32 lbl_80346D98;
extern s32 lbl_80346D9C;
void UpdateResidentActionEffects(void*, s32, s32);
}

#ifndef AWL_HOST
inline bool Class_802A98BC::ChangeAction(u32 flags) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
        ReplaceResidentAction(16, &Field<u8>(resident, 0x2B8), resident, &args);
        return true;
    }
    return false;
}

#endif

bool Class_802A98BC::Handle(u32 flags) {
#ifdef AWL_HOST
    if (!HandleResidentSequenceExitOverride(this, flags)) {
        UpdateResidentActionEffects(resident, flags, target.id);
#else
    if (!ChangeAction(flags)) {
        UpdateResidentActionEffects(resident, flags, target.target.id);
#endif
        first.Add(lbl_80346D98);
        second.Add(lbl_80346D9C);
        return false;
    }
    return true;
}
