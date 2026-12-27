#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#else
struct Class_802A9854 {
    Class_802A9854(const Class_802A9854&);

    virtual ~Class_802A9854() {}

    u32 field04;
    const void* records;
    u32 count;
    u32 Select() const;
};

struct Class_802A977C {
    Class_802A977C(const Class_802A977C&);

    virtual ~Class_802A977C() {}

    const void* record;
    u32 index;
    bool Empty() const;
    Class_802A9854 Options() const;
    s32 Action(u32 index) const;
};

struct Class_802C4620 {
    Class_802C4620(const Class_802C4620&);
    virtual ~Class_802C4620();
    u8 data[0x18];
    Class_802A977C Actions() const;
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

#endif
struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

extern "C" u32 ReadFirstResidentTraitScore(const Class_802A8E0C*);

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionTriple {
    PairData data;
    u8 third;
};

struct ActionData {
    s32 kind;
    s32 id;
    f32 amount;
    s32 option;
};

struct ActionArgs {
    s32 type;

    union {
        struct {
            ActionPair pair;
            u8 third;
        } triple;

        ActionData data;
    };

    s32 unused;

    explicit ActionArgs(const ActionTriple& source) : type(5) {
        ActionTriple local;
        local.data = source.data;
        local.third = source.third;
        triple.pair = local.data.pair;
        triple.third = local.third;
    }

    explicit ActionArgs(const ActionData& source) : type(3) {
        ActionData local = source;
        data.kind = local.kind;
        data.id = local.id;
        data.amount = local.amount;
        data.option = local.option;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, const ActionArgs&);
ActionData MakeIndexedResidentMotion(s32, s32);

extern const PairData defaultActionTriplePair;
extern const u8 defaultActionTripleThird;
extern u32 lbl_80346DC0, lbl_80346DC4, lbl_80346DC8, lbl_80346DCC;
ResidentSave* GetResidentSave(Resident*);
}

static inline u32 RandomRange(const u32& first, const u32& end) {
    return first + NextRandom() % (end - first + 1);
}

#ifdef AWL_HOST
extern "C" bool TryChangeResidentSequenceMotion(ResidentSequenceMotion* self, u32) {
    Resident* actor = self->resident;
    Class_802A8E0C profile(actor->id);
    if (self->elapsed == self->duration) {
        ActionTriple value = {};
        ReplaceResidentAction(13, actor->mainStorage, actor, ActionArgs(value));
        return true;
    }
    if (self->elapsed >= self->minimum) {
        if (ReadFirstResidentTraitScore(&profile) > RandomRange(lbl_80346DC0, lbl_80346DC4))
            self->elapsed = self->duration;
    } else if (self->timer == self->interval) {
        self->timer = 0;
        if (100 - ReadFirstResidentTraitScore(&profile) > RandomRange(lbl_80346DC8, lbl_80346DCC)) {
            const s32 action = ResidentSequence(actor).GroupAction();
            if (action >= 0) {
                ActionArgs args(MakeIndexedResidentMotion(action, 0));
                ReplaceResidentAction(17, actor->priorityStorage, actor, args);
                return true;
            }
        }
    }
    return false;
}
#else
static inline s32 ResidentId(void* self) {
    return Field<Resident*>(self, 8)->id;
}

static inline void StartAction(void* self, s32 action) {
    ActionArgs args(MakeIndexedResidentMotion(action, 0));
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(17, resident + 0x2B8, resident, args);
}

extern "C" s32 TryChangeResidentSequenceMotion(void* self) {
    s32 id = ResidentId(self);
    Class_802A8E0C profile(id);
    u32& elapsed = Field<u32>(self, 0xC);
    if (elapsed == Field<u32>(self, 0x10)) {
        ActionTriple value;
        value.data = defaultActionTriplePair;
        value.third = defaultActionTripleThird;
        value.data.pair.first = 0;
        value.data.pair.second = 0;
        value.third = 0;
        ReplaceResidentAction(13, Field<u8*>(self, 8) + 0x1B8, Field<Resident*>(self, 8), ActionArgs(value));
        return 1;
    }
    if (elapsed >= Field<u32>(self, 0x24)) {
        u32 roll = RandomRange(lbl_80346DC0, lbl_80346DC4);
        if (ReadFirstResidentTraitScore(&profile) > roll) {
            elapsed = Field<u32>(self, 0x10);
        }
    } else if (Field<u32>(self, 0x18) == Field<u32>(self, 0x1C)) {
        Field<u32>(self, 0x18) = Field<u32>(self, 0x20);
        u32 roll = RandomRange(lbl_80346DC8, lbl_80346DCC);
        if (100 - ReadFirstResidentTraitScore(&profile) > roll) {
            ResidentSave* save = GetResidentSave(Field<Resident*>(self, 8));
            Class_802A9B18 choices(id);
            Class_802A9B30 choice(choices.At(Field<u8>(save, 0x26)));
            Class_802C4620 entry(choice.At(Field<u8>(save, 0x27)));
            Class_802A977C actions(entry.Actions());
            if (!actions.Empty()) {
                Class_802A9854 options(actions.Options());
                s32 action = actions.Action(options.Select());
                if (action >= 0) {
                    StartAction(self, action);
                    return 1;
                }
            }
        }
    }
    return 0;
}
#endif
