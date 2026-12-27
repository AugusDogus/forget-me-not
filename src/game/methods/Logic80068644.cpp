#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"

extern "C" {
void PlayResidentStateMotion(Resident*, s32, s32);
void PlayResidentIndexedMotion(Resident*, s32, s32);
void TryTakeFamilyBoxItem(ResidentSequenceMotion*, s32);
}

Class_802A9788::Class_802A9788(Resident* actor)
    : ResidentAction(12, actor), elapsed(0), duration(0), timer(0), interval(0), minimum(0) {
    const ResidentSequence step(actor);
    const ResidentMotion::Move* move = step.Movement();
    if (move) {
        duration = move->maxDuration;
        minimum = move->minDuration;
        interval = move->interval;
    }
    const s32 action = step.Action(false);
    if (action != -1) {
        PlayResidentIndexedMotion(resident, action, 0);
        TryTakeFamilyBoxItem(this, action);
    } else {
        PlayResidentStateMotion(resident, 0, 0);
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
    Class_802A9854 Options(bool alternate) const;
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
void PlayResidentStateMotion(Resident*, s32, s32);
void PlayResidentIndexedMotion(Resident*, s32, s32);
void TryTakeFamilyBoxItem(void*, s32);
}

struct Class_802A9788 : Class_802A9AC4 {
    virtual ~Class_802A9788();
    ActionCounter first;
    ActionCounter second;
    u32 mode;

    explicit Class_802A9788(Resident* actor);
};

Class_802A9788::Class_802A9788(Resident* actor) : Class_802A9AC4(12, actor), mode(0) {
    ResidentSave* save = GetResidentSave(resident);
    Class_802A9B18 choices(resident->id);
    Class_802A9B30 choice(choices.At(Field<u8>(save, 0x26)));
    Class_802C4620 entry(choice.At(Field<u8>(save, 0x27)));
    first.Reset(0, entry.FirstDuration());
    mode = entry.Mode();
    second.Reset(0, entry.SecondDuration());
    s32 action = entry.Action(0);
    if (action != -1) {
        PlayResidentIndexedMotion(resident, action, 0);
        TryTakeFamilyBoxItem(this, action);
    } else {
        PlayResidentStateMotion(resident, 0, 0);
    }
}
#endif
