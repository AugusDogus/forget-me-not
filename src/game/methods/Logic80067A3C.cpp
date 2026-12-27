#include "game/Memory.h"
#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/ResidentSequence.h"

extern "C" {
u8 SetResidentActionSequenceStep(ResidentSave*, u8);
u32 SelectResidentWeight(const u8*, u32);

void PlayResidentIndexedMotion(Resident*, s32, s32);
}

u32 ResidentSequence::Next(bool alternate) const {
    if (!command) return 0;
    u32 offset;
    switch (command->kind) {
    case ResidentMotion::MoveCommand:
        offset = schedule.moves[command->index].weights;
        break;
    case ResidentMotion::BranchCommand: {
        const ResidentMotion::Branch& branch = schedule.branches[command->index];
        offset = alternate ? branch.alternateWeights : branch.weights;
        break;
    }
    case ResidentMotion::TargetCommand:
        offset = schedule.targets[command->index].weights;
        break;
    default:
        return 0;
    }
    const u32 next = SelectResidentWeight(schedule.weights + offset, rule->commandCount);
    return next < rule->commandCount ? next : 0;
}

s32 ResidentSequence::GroupAction() const {
    const ResidentMotion::Move* move = Movement();
    if (!move || move->group < 0) return -1;
    const ResidentMotion::ActionGroup& group = schedule.groups[move->group];
    const u32 index = SelectResidentWeight(schedule.weights + group.weights, group.count);
    return index < group.count ? schedule.actions[group.firstAction + index] : -1;
}

struct ActionArgs {
    s32 type;
    u8 active, alternate, finalStep;
};

Class_802A981C::Class_802A981C(Resident* actor, const ActionArgs& args)
    : ResidentAction(10, actor), active(args.active != 0), state(active ? -1 : 7) {
    const u32 next = active ? ResidentSequence(actor).Next(args.alternate != 0) : 0;
    SetResidentActionSequenceStep(GetResidentSave(actor), next);
}

Class_802A96F8::Class_802A96F8(Resident* actor, const ActionArgs& args)
    : ResidentAction(13, actor), leaving(args.active != 0), alternate(args.alternate != 0),
      finalStep(args.finalStep != 0), done(false), state(leaving ? 8 : -1) {
    const s32 motion = ResidentSequence(actor).Action(true);
    if (motion != -1 && !alternate) {
        PlayResidentIndexedMotion(actor, motion, 0);
    } else {
        done = true;
    }
}

Class_802A9330::Class_802A9330(Resident* actor, const ActionArgs& args)
    : ResidentAction(29, actor), alternate(args.active), finalStep(args.alternate), target(-1) {}

Class_802A92F8::Class_802A92F8(Resident* actor, const ActionArgs& args)
    : ResidentAction(30, actor), alternateAction(args.active != 0), alternateDialog(args.alternate != 0),
      index(0), state(0), next(*gClock) {}

void* operator new(size_t, void*);

extern "C" ResidentAction* ConstructResidentSequenceAction(s32 type, void* storage, Resident* actor,
                                                           const ActionArgs& args) {
    switch (type) {
    case 10: return new (storage) ResidentSequenceSelect(actor, args);
    case 11: return new (storage) ResidentSequenceTurn(actor);
    case 12: return new (storage) ResidentSequenceMotion(actor);
    case 13: return new (storage) ResidentSequenceExit(actor, args);
    case 29: return new (storage) ResidentPartnerSearch(actor, args);
    case 30: return new (storage) ResidentPartnerDialogue(actor, args);
    default: return NULL;
    }
}
#else
struct Class_802A9854 {
    Class_802A9854(const Class_802A9854&);

    virtual ~Class_802A9854() {}

    u32 field04;
    const void* records;
    u32 count;
    u32 Select() const;
};

struct Class_802C4620 {
    Class_802C4620(const Class_802C4620&);
    virtual ~Class_802C4620();
    u8 data[0x18];
    bool Empty() const;
    Class_802A9854 Options(s32 alternate) const;
    u32 FirstDuration() const;
    u32 Mode() const;
    u32 SecondDuration() const;
    s32 Action(u32 index) const;
};

struct Class_802A9B30 {
    Class_802A9B30(const Class_802A9B30&);

    virtual ~Class_802A9B30() {}

    const void* record;
    u32 index;
    Class_802C4620 At(u32 index) const;
};

struct Class_802A9B18 {
    explicit Class_802A9B18(s32 id);

    virtual ~Class_802A9B18() {}

    const void* records;
    Class_802A9B30 At(u32 index) const;
};

struct Class_802A9AC4 {
    s32 type;

    virtual ~Class_802A9AC4() {}

    Resident* resident;

    Class_802A9AC4(s32 kind, Resident* actor) : type(kind), resident(actor) {}
};

extern "C" ResidentSave* GetResidentSave(Resident*);
extern "C" u8 SetResidentActionSequenceStep(ResidentSave*, u32);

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
    PairData data;
};

struct Class_802A981C : Class_802A9AC4 {
    virtual ~Class_802A981C();
    PairData flags;
    s32 state;

    Class_802A981C(Resident* actor, const ActionArgs& args);
};

Class_802A981C::Class_802A981C(Resident* actor, const ActionArgs& args)
    : Class_802A9AC4(10, actor), flags(args.data), state(-1) {
    s32 id = resident->id;
    u32 index;
    ResidentSave* save = GetResidentSave(resident);
    index = Field<u8>(save, 0x26);
    u32 current = Field<u8>(save, 0x27);
    u32 next;
    if (flags.pair.first) {
        Class_802A9B18 choices(id);
        Class_802A9B30 choice(choices.At(index));
        Class_802C4620 entry(choice.At(current));
        Class_802A9854 options(entry.Options(flags.pair.second ? 1 : 0));
        next = options.Select();
    } else {
        next = 0;
    }
    {
        Class_802C4620 entry(Class_802A9B18(id).At(index).At(next));
        if (entry.Empty()) {
            next = 0;
        }
    }
    SetResidentActionSequenceStep(save, next);
    if (!flags.pair.first) {
        state = 7;
    }
}
#endif
