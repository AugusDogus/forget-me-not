#include "game/ResidentDirections.inl"
#include "game/ResidentAction.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Random.h"
#include "game/Task.h"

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

Class_802A9918::~Class_802A9918() {}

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
        s32 id = target.target.id;
        s32 chance = 70;
        if (RoomActors::Slot(id) != 0) {
            s32 actor = Field<s32>(Field<void*>(resident, 0x14), 4);
            if (SendActorMessage(Class_802971C8(actor, ResolveEventActorId(id), 28, 0x10000000)) == 1) {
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
void* ReplaceResidentAction(s32, void*, void*, void*);

extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
extern s32 lbl_80346D98;
extern s32 lbl_80346D9C;
void UpdateResidentActionEffects(void*, s32, s32);
}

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

bool Class_802A98BC::Handle(u32 flags) {
    if (!ChangeAction(flags)) {
        UpdateResidentActionEffects(resident, flags, target.target.id);
        first.Add(lbl_80346D98);
        second.Add(lbl_80346D9C);
        return false;
    }
    return true;
}
