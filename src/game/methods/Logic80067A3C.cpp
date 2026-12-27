#include "game/Field.h"
#include "game/RoomActors.h"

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
