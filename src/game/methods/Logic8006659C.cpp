#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentTarget.h"
#include "game/ResidentTargetActions.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

struct ActionState;
extern "C" {
extern u32 lbl_80346D94;
s32 GetResidentModelVariant(Resident*);
bool IsAnimalActorId(s32);
bool IsResidentMoodHigh(Resident*);
bool IsResidentMoodLow(Resident*);
bool IsResidentActivityScoreHigh(const Resident*);
bool IsResidentActivityScoreLow(const Resident*);
s32 GetResidentVariantForMotionBank(ActionState*, s32);
s32 GetResidentMotionBank(s32, s32);
void ActivateResidentTargetAction(ResidentTargetAction*);
void DeactivateResidentTargetAction(ResidentTargetAction*);
}

static bool MatchesTarget(Resident* actor, const ResidentTarget& target, u32 condition) {
    switch (condition) {
    case 1: return actor->id == 1 && target.id == gSaveGame->spouse;
    case 2: return IsAnimalActorId(target.id) && IsResidentMoodHigh(actor);
    case 3: return IsResidentMoodHigh(actor);
    case 4: return IsResidentMoodLow(actor);
    case 5: return IsResidentActivityScoreHigh(actor);
    case 6: return IsResidentActivityScoreLow(actor);
    case 7: return (target.flags & 2) != 0;
    case 8: return target.id == 1;
    default: return true;
    }
}

Class_802A98BC::Class_802A98BC(Resident* actor, const ResidentTarget& value)
    : ResidentAction(8, actor), target(value), mode(0), selected(0), active(true) {
    const ResidentTargetActions::Actions& choices = residentTargetActions[RoomActors::Slot(actor->id)];
    const u32 chapter = gClock->Chapter();
    const s32 current = GetResidentModelVariant(actor);
    u32 candidates[10];
    u32 count = 0;
    for (u32 i = 0; i < choices.ruleCount; ++i) {
        const ResidentTargetActions::Rule& rule = choices.rules[i];
        if (!(rule.chapters & (1U << chapter)) || !MatchesTarget(actor, target, rule.condition)) continue;
        if (rule.variant >= 0) {
            const s32 bank = GetResidentMotionBank(actor->id, rule.variant);
            if (GetResidentVariantForMotionBank(NULL, bank) != current) continue;
        }
        if (count < 10) candidates[count++] = i;
    }
    const u32 start = lbl_80346D94;
    if (count > start) selected = candidates[start + NextRandom() % (count - start)];
    if (choices.ruleCount) {
        const ResidentTargetActions::Rule& rule = choices.rules[selected];
        first.maximum = rule.firstDuration;
        mode = rule.mode;
        second.maximum = rule.secondDuration;
    }
    if (target.flags & 4) ActivateResidentTargetAction(this);
    else DeactivateResidentTargetAction(this);
    if (actor->id == 1 && !(target.flags & 1)) gRuntimeState->field578 = target.id;
}
#else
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

struct ActionArgs {
    s32 type;
    ActionTargetData data;
};

struct Class_802A9900 {
    Class_802A9900(const Class_802A9900&);

    virtual ~Class_802A9900() {}

    const void* record;

    bool InChapter(u32 chapter) const;
    u32 Condition() const;
    s32 Variant() const;
    u32 FirstDuration() const;
    u32 Mode() const;
    u32 SecondDuration() const;
};

struct Class_802A98F4 {
    explicit Class_802A98F4(s32 actor);

    virtual ~Class_802A98F4() {}

    const void* records;
    u32 Count() const;
    Class_802A9900 At(u32 index) const;
};

struct Class_802A990C {
    virtual ~Class_802A990C() {}

    u32 count;
    u32 indices[10];

    const u32& At(u32 i) const {
        return indices[i];
    }

    Class_802A990C() : count(0) {}
};

struct ActionCounter {
    u32 value;
    u32 maximum;
    u32 minimum;

    ActionCounter() {
        Reset(0, 0);
    }

    void Reset(u32 start, u32 end) {
        if (end > start) {
            minimum = start;
            maximum = end;
        } else {
            minimum = end;
            maximum = start;
        }
        value = start;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};

extern "C" {
extern u32 lbl_80346D94;
extern void* gRuntimeState;
extern void* gSaveGame;
ResidentSave* GetResidentSave(Resident*);
s32 GetResidentModelVariant(Resident*);
void ClearResidentTargetCandidates(Class_802A990C*);
Class_802A990C* AppendResidentTargetRuleCandidate(Class_802A990C*, const u32*);
bool IsAnimalActorId(s32);
bool IsResidentMoodHigh(Resident*);
bool IsResidentMoodLow(Resident*);
bool IsResidentActivityScoreHigh(Resident*);
bool IsResidentActivityScoreLow(Resident*);
s32 GetResidentVariantForMotionBank(s32, s32);
s32 GetResidentMotionBank(s32, s32);
void ActivateResidentTargetAction(void*);
void DeactivateResidentTargetAction(void*);
}

struct Class_802A9AC4 {
    s32 type;

    virtual ~Class_802A9AC4() {}

    Resident* resident;

    Class_802A9AC4(s32 kind, Resident* actor) : type(kind), resident(actor) {}
};

struct Class_802A98BC : Class_802A9AC4 {
    virtual ~Class_802A98BC();
    ActionTargetData target;
    ActionCounter first;
    ActionCounter second;
    u32 mode;
    u32 selected;
    bool active;

    Class_802A98BC(Resident* actor, const ActionArgs& args);
};

Class_802A98BC::Class_802A98BC(Resident* actor, const ActionArgs& args)
    : Class_802A9AC4(8, actor), target(args.data), mode(0), selected(0), active(true) {
    ActionTargetData input = args.data;
    s32 id = resident->id;
    Class_802A98F4 choices(id);
    s32 destination;
    u32 chapter = gClock->Chapter();
    GetResidentSave(resident);
    destination = target.target.id;
    s32 current = GetResidentModelVariant(resident);
    Class_802A990C candidates;
    ClearResidentTargetCandidates(&candidates);
    for (u32 i = 0; i < choices.Count(); ++i) {
        Class_802A9900 choice(choices.At(i));
        if (!choice.InChapter(chapter)) {
            continue;
        }
        switch (choice.Condition()) {
        case 1:
            if (id != 1 || destination != Field<s32>(gSaveGame, 0x27E54)) {
                continue;
            }
            break;
        case 2:
            if (!IsAnimalActorId(destination)) {
                continue;
            }
        case 3:
            if (!IsResidentMoodHigh(resident)) {
                continue;
            }
            break;
        case 4:
            if (!IsResidentMoodLow(resident)) {
                continue;
            }
            break;
        case 5:
            if (!IsResidentActivityScoreHigh(resident)) {
                continue;
            }
            break;
        case 6:
            if (!IsResidentActivityScoreLow(resident)) {
                continue;
            }
            break;
        case 7:
            if (!(target.target.flags & 2)) {
                continue;
            }
            break;
        case 8:
            if (destination != 1) {
                continue;
            }
            break;
        }
        if (choice.Variant() >= 0) {
            s32 next = GetResidentVariantForMotionBank(id, GetResidentMotionBank(id, choice.Variant()));
            if (next != current) {
                continue;
            }
        }
        if (candidates.count < 10) {
            AppendResidentTargetRuleCandidate(&candidates, &i);
        }
    }
    if (candidates.count) {
        u32 last = candidates.count - 1;
        u32 start = lbl_80346D94;
        selected = candidates.At(start + NextRandom() % (last - start + 1));
    } else {
        selected = 0;
    }

    Class_802A9900 choice(choices.At(selected));
    first.Reset(0, choice.FirstDuration());
    mode = choice.Mode();
    second.Reset(0, choice.SecondDuration());
    if (input.target.flags & 4) {
        ActivateResidentTargetAction(this);
    } else {
        DeactivateResidentTargetAction(this);
    }
    if (id == 1 && !(target.target.flags & 1)) {
        Field<s32>(gRuntimeState, 0x578) = destination;
    }
}
#endif
