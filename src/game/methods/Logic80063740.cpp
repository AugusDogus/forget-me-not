#include "game/Field.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ResidentTask.h"
#endif

#ifdef __MWERKS__
void* operator new(size_t, void*);
#else
#include <math.h>
#include <new>
#endif

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

struct IdleBehavior;

extern "C" {
u32 ReadThirdResidentTraitScore(const Class_802A8E0C*);
u32 ReadFirstResidentTraitScore(const Class_802A8E0C*);
ResidentSave* GetResidentSave(Resident*);
s32 GetResidentSchedulePhase(Resident*);
u32 GetResidentRouteTimerLimit(Resident*);
void ResetResidentActionTimer(ResidentSave*, u32, u32);
void RecordResidentLocation(ResidentSave*, s16);
IdleBehavior* ConstructIdleResidentMode(void*, Resident*);
void* ReplaceResidentMode(s32, void*, Resident*);
extern const f32 floatNaN[];
extern const f32 floatInfinity[];
}

static inline f64 ResidentSqrt(f64 value) {
#ifdef __MWERKS__
    if (value > 0.0) {
        f64 x = __frsqrte(value);
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        x = 0.5 * x * (3.0 - value * (x * x));
        return value * x;
    }
    if (0.0 == value) {
        return 0.0;
    }
    return value ? floatNaN[0] : floatInfinity[0];
#else
    return sqrt(value);
#endif
}

struct ActionTimer {
    u32 value;
    u32 maximum;
    u32 minimum;

    ActionTimer(u32 initial, u32 first, u32 last) {
        if (first < last) {
            minimum = first;
            maximum = last;
        } else {
            minimum = last;
            maximum = first;
        }
        value = initial;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};

#ifdef AWL_HOST
typedef ResidentTask Class_802A90A8;

ResidentTask::ResidentTask(s32 kind, Resident* actor) : type(kind), resident(actor) {
    ConstructIdleResidentMode(resident->behaviorStorage, resident);
}

void ResidentTask::Start(s32 action) {
    ReplaceResidentMode(action, resident->behaviorStorage, resident);
}
#else
struct Class_802A90A8 {
    s32 type;
    virtual ~Class_802A90A8();
    Resident* resident;

    Class_802A90A8(s32 kind, Resident* actor) : type(kind), resident(actor) {
        ConstructIdleResidentMode(&Field<u8>(resident, 0x198), resident);
    }

    s32 ActorId() const {
        return resident->id;
    }

    void Start(s32 action) {
        ReplaceResidentMode(action, &Field<u8>(resident, 0x198), resident);
    }
};

#endif

struct Class_802A9070 : Class_802A90A8 {
    Class_802A9070(Resident*, bool);
    u8 data[8];
};

struct Class_802A903C : Class_802A90A8 {
    Class_802A903C(Resident*, bool);
    u8 data[4];
};

struct Class_802A9020 : Class_802A90A8 {
    virtual ~Class_802A9020();
    ActionTimer timer;

    explicit Class_802A9020(Resident* actor)
        : Class_802A90A8(3, actor), timer(0, 0, GetResidentRouteTimerLimit(actor)) {
        Start(2);
    }
};

static inline u32 ActionDuration(ResidentSave* save, const Class_802A8E0C& profile, f32 scale,
                                 u32 mood) {
    u32 stat = ReadFirstResidentTraitScore(&profile);
    f32 base = static_cast<f32>(stat + mood);
    base = 10.0f * base;
#ifdef AWL_HOST
    f32 adjustment = 1.5f + -1.0f * (save->energy / 150000.0f);
#else
    f32 adjustment = 1.5f + -1.0f * (Field<u32>(save, 8) / 150000.0f);
#endif
    return static_cast<u32>(scale * (base * adjustment));
}

struct Class_802A9004 : Class_802A90A8 {
    virtual ~Class_802A9004();
    s32 state;

    Class_802A9004(Resident* actor, bool resume) : Class_802A90A8(5, actor), state(0) {
        u32 mood;
        s32 id = resident->id;
        if (!resume) {
            ResidentSave* save = GetResidentSave(resident);
            Class_802A8E0C profile(id);
            f32 scale = GetResidentSchedulePhase(resident) == 1 ? 1.0f : 1 - ReadThirdResidentTraitScore(&profile) / 150;
#ifdef AWL_HOST
            mood = save->mood;
#else
            mood = Field<u8>(save, 7);
#endif
            ResetResidentActionTimer(save, ActionDuration(save, profile, scale, mood), 0);
            RecordResidentLocation(save, save->location);
        }
        Start(3);
    }
};

struct Class_802A8FE8 : Class_802A90A8 {
    virtual ~Class_802A8FE8();
    ActionTimer timer;
    bool restore;

    Class_802A8FE8(Resident* actor, bool resume)
        : Class_802A90A8(6, actor), timer(0, 0, GetResidentRouteTimerLimit(actor)), restore(true) {
        s32 id = ActorId();
        ResidentSave* save = GetResidentSave(resident);
        if (!resume) {
            Class_802A8E0C profile(id);
            u32 minimum = static_cast<u32>(15.0 * ResidentSqrt(ReadFirstResidentTraitScore(&profile)));
            f32 scale = GetResidentSchedulePhase(resident) == 1 ? 1.0f : 1.0f - ReadThirdResidentTraitScore(&profile) / 150.0f;
#ifdef AWL_HOST
            ResetResidentActionTimer(save, minimum + ActionDuration(save, profile, scale, save->mood),
#else
            ResetResidentActionTimer(save, minimum + ActionDuration(save, profile, scale, Field<u8>(save, 7)),
#endif
                        minimum);
        }
        Start(2);
    }
};

struct Class_802A8FCC : Class_802A90A8 {
    virtual ~Class_802A8FCC();

    explicit Class_802A8FCC(Resident* actor) : Class_802A90A8(4, actor) {
        Start(4);
    }
};

struct Class_802A8FB0 : Class_802A90A8 {
    virtual ~Class_802A8FB0();

    explicit Class_802A8FB0(Resident* actor) : Class_802A90A8(7, actor) {
        Start(5);
    }
};

struct Class_802A8F94 : Class_802A90A8 {
    virtual ~Class_802A8F94();

    explicit Class_802A8F94(Resident* actor) : Class_802A90A8(8, actor) {
        Start(6);
    }
};

struct Class_802A908C : Class_802A90A8 {
    virtual ~Class_802A908C();

    explicit Class_802A908C(Resident* actor) : Class_802A90A8(0, actor) {
        Start(0);
    }
};

extern "C" Class_802A90A8* ConstructResidentTask(u32 type, void* storage, Resident* resident, bool resume) {
    switch (type) {
    case 1:
        return new (storage) Class_802A9070(resident, resume);
    case 2:
        return new (storage) Class_802A903C(resident, resume);
    case 3:
        return new (storage) Class_802A9020(resident);
    case 5:
        return new (storage) Class_802A9004(resident, resume);
    case 4:
        return new (storage) Class_802A8FCC(resident);
    case 6:
        return new (storage) Class_802A8FE8(resident, resume);
    case 7:
        return new (storage) Class_802A8FB0(resident);
    case 8:
        return new (storage) Class_802A8F94(resident);
    default:
        return new (storage) Class_802A908C(resident);
    }
}
