#include "game/Memory.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Room.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

void* operator new(size_t, void*);

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

union RoomActionData {
    RoomAction room;
    u32 words[4];
};

#ifdef AWL_HOST
typedef ResidentPlaybackMode ActionData;
#else
struct ActionData {
    s32 kind;
    s32 id;
    f32 amount;
    s32 option;
};
#endif

struct ActionEntry {
    u8 flag;
    u16 id;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;

    union {
        ActionEntryData entry;
#ifdef AWL_HOST
        ResidentTarget target;
#endif
        RoomActionData room;
        ActionData mode;

        struct {
            PairData flags;
            u8 third;
        } triple;

        s32 option;
    };

    ActionArgs() : type(0) {}
};

#ifdef AWL_HOST
typedef ResidentPlaybackMode ResidentMode;

static inline s32 MotionId(const ResidentMode& mode) {
    return mode.mode == 1 || mode.mode == 3 ? -1 : mode.variant;
}
#else
struct ResidentMode {
    s32 kind;
    s32 id;
    f32 amount;
    s32 option;

    ResidentMode(const ResidentMode&);

    bool IsSpecial() const {
        return kind == 1 || kind == 3;
    }

    s32 GetId() const {
        return !IsSpecial() ? id : -1;
    }
};

#endif

struct Class_802C11A8 {
    Class_802C11A8();
    virtual ~Class_802C11A8();
    u8 data[0x6C];

    void Reset();
    void Set(const Vec* points, u32 count, f32 speed);
    void SetMode(s32 mode);
    void Start(const Vec& position);
    void SetRoom(s32 room, const Vec& position);
};

struct Class_802A9684 {
    explicit Class_802A9684(s32 path);

    virtual ~Class_802A9684() {}

    const void* record;
    u32 Count() const;
    const Vec* Points() const;
};

struct Class_802C4620 {
    Class_802C4620(const Class_802C4620&);
    virtual ~Class_802C4620();
    u8 data[0x18];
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

extern "C" {
extern u32 lbl_80346DD0, lbl_80346DD4;
extern u32 lbl_80346E10, lbl_80346E14;
extern const s8 lbl_8034A500[4];
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gEventManager;
extern void* gSaveGame;
#endif
void PlayResidentStateMotion(Resident*, s32, s32);
void PlayResidentIndexedMotion(Resident*, s32, s32);
void ApplyResidentMotionMode(Resident*, const ResidentMode&, s32);
ResidentSave* GetResidentSave(Resident*);
u32 SetInteractiveChildHoldTicks(Resident*, u32);
u32 SetHeldChildStickUpCount(Resident*, u32);
u32 SetHeldChildYButtonCount(Resident*, u32);
u32 SetHeldChildXButtonCount(Resident*, u32);
u32 SetChildCarryTicks(Resident*, u32);
void AttachResidentForCarrying(Resident*);
bool SetResidentPresetRouteActive(Resident*, u32, bool);
ResidentMode CopyResidentMotionMode(const ActionData*);
ResidentMode BuildResidentStateMotionMode(const ResidentMode&, s32);
void InitializeResidentMovementSpeed(void*);
s32 ChangeResidentValue(ResidentSave*, s32, s32);
u8 SetResidentMood(ResidentSave*, s32);
void ActivateEventScript(void*);
bool IsActorControlledByEvent(void*, s32);
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
}

static inline u32 RandomRange(const u32& first, const u32& last) {
    return first + NextRandom() % (last - first + 1);
}

struct Class_802A00C8 {
#ifdef AWL_HOST
    // BeginTurnTowardPoint expects a word before the two vectors on both targets.
    u32 field00;
#else
    virtual ~Class_802A00C8() {}
#endif

    Vec start;
    Vec end;
    f32 distance;

    Class_802A00C8() : start(unitZ), end(unitZ), distance(0.0f) {
        BeginTurnTowardPoint(this, &unitZ, &origin, &unitZ);
    }
};

struct ResidentAction {
    s32 type;
    virtual ~ResidentAction();
    Resident* resident;

    ResidentAction(s32 type, Resident* resident) : type(type), resident(resident) {}
};

struct EmptyAction : ResidentAction {
    virtual ~EmptyAction();

    explicit EmptyAction(Resident* resident) : ResidentAction(0, resident) {}
};

struct Class_802A9A8C : ResidentAction {
    virtual ~Class_802A9A8C();

    explicit Class_802A9A8C(Resident* actor) : ResidentAction(1, actor) {
        PlayResidentStateMotion(resident, 0, 0);
    }
};

struct Class_802A9690 : ResidentAction {
    virtual ~Class_802A9690();
    u8 data[0xF4 - 0xC];
    Class_802A9690(Resident*, const ActionArgs&);
};

#ifdef AWL_HOST
extern "C" ResidentAction* ConstructResidentWaypoint(void*, Resident*, const RoomAction&);
#else
struct Class_802A964C : ResidentAction {
    virtual ~Class_802A964C();
    RoomActionData action;
    f32 speed;
    s32 state;
    Class_802C11A8 path;
    void* history;

    Class_802A964C(Resident* actor, const ActionArgs& args)
        : ResidentAction(3, actor), action(args.room), speed(0.0f), state(0),
          history(&Field<u8>(actor, 0xF8)) {
        path.Reset();
        GetResidentSave(resident);
        InitializeResidentMovementSpeed(this);
        if (!(action.room.flags & 4)) {
            const Vec* points = &Field<Vec>(resident, 0x358);
            path.Set(points, Field<u32>(resident, 0x148), speed);
            path.SetMode(1);
            path.Start(Field<Vec>(resident, 0x4C));
        } else {
            Class_802A9684 route(lbl_8034A500[RandomRange(lbl_80346DD0, lbl_80346DD4)]);
            path.Set(route.Points(), route.Count(), speed);
            path.SetMode(1);
            path.Start(Field<Vec>(resident, 0x4C));
            SetResidentPresetRouteActive(resident, resident->id != 13 ? 1 : 0, true);
        }
        if (action.room.target != -1) {
            MapChangePoint point(action.room.target);
            const Vec& position = point.record->position;
            path.SetRoom(point.Room(), position);
        }
    }
};
#endif

struct Class_802A9608 : ResidentAction {
    virtual ~Class_802A9608();
    u8 data[0xD4 - 0xC];
    Class_802A9608(Resident*, const ActionArgs&);
};

struct Class_802A95D0 : ResidentAction {
    virtual ~Class_802A95D0();
    u8 data[0xBC - 0xC];
    Class_802A95D0(Resident*, const ActionArgs&);
};

#ifdef AWL_HOST
extern "C" ResidentAction* ConstructResidentTargetAction(s32, void*, Resident*, const ResidentTarget&);
#else
struct Class_802A9974 : ResidentAction {
    virtual ~Class_802A9974();
    ActionEntryData entry;
    s32 state;

    Class_802A9974(Resident* actor, const ActionArgs& args)
        : ResidentAction(6, actor), entry(args.entry), state(0) {}
};

struct Class_802A9918 : ResidentAction {
    virtual ~Class_802A9918();
    u8 data[0x58 - 0xC];
    Class_802A9918(Resident*, const ActionArgs&);
};

struct Class_802A98BC : ResidentAction {
    virtual ~Class_802A98BC();
    u8 data[0x44 - 0xC];
    Class_802A98BC(Resident*, const ActionArgs&);
};

struct Class_802A9860 : ResidentAction {
    virtual ~Class_802A9860();
    ActionEntryData entry;

    Class_802A9860(Resident* actor, const ActionArgs& args)
        : ResidentAction(9, actor), entry(args.entry) {
        ActivateEventScript(&Field<u8>(gEventManager, 0x60));
    }
};

#endif

#ifdef AWL_HOST
extern "C" ResidentAction* ConstructResidentSequenceAction(s32, void*, Resident*, const ActionArgs&);
#else
struct Class_802A981C : ResidentAction {
    virtual ~Class_802A981C();
    u8 data[0x14 - 0xC];
    Class_802A981C(Resident*, const ActionArgs&);
};

struct Class_802A97C0 : ResidentAction {
    virtual ~Class_802A97C0();
    u8 data[0x2C - 0xC];
    Class_802A97C0(Resident*, const ActionArgs&);
};

struct Class_802A9788 : ResidentAction {
    virtual ~Class_802A9788();
    u8 data[0x28 - 0xC];
    Class_802A9788(Resident*, const ActionArgs&);
};

struct Class_802A96F8 : ResidentAction {
    virtual ~Class_802A96F8();
    PairData flags;
    u8 third;
    bool done;
    s32 state;

    Class_802A96F8(Resident* actor, const ActionArgs& args)
        : ResidentAction(13, actor), flags(args.triple.flags), third(args.triple.third),
          done(false), state(-1) {
        s32 id = resident->id;
        ResidentSave* save = GetResidentSave(resident);
        Class_802A9B18 choices(id);
        Class_802A9B30 choice(choices.At(Field<u8>(save, 0x26)));
        Class_802C4620 entry(choice.At(Field<u8>(save, 0x27)));
        s32 action = entry.Action(1);
        if (action != -1 && !flags.pair.second) {
            PlayResidentIndexedMotion(resident, action, 0);
        } else {
            done = true;
        }
        if (flags.pair.first) {
            state = 8;
        }
    }
};

#endif

struct Class_802A9A54 : ResidentAction {
    virtual ~Class_802A9A54();

    explicit Class_802A9A54(Resident* actor) : ResidentAction(14, actor) {}
};

struct Class_802A9A1C : ResidentAction {
    virtual ~Class_802A9A1C();

    explicit Class_802A9A1C(Resident* actor) : ResidentAction(15, actor) {}
};

struct Class_802A99E4 : ResidentAction {
    virtual ~Class_802A99E4();
    ActionEntryData entry;

    ResidentMode NextMode() const {
#ifdef AWL_HOST
        const ResidentMode& mode = *resident;
        if (!entry.entry.flag && MotionId(mode) != -1) {
#else
        ResidentMode mode(Field<ResidentMode>(resident, 0x120));
        if (!entry.entry.flag && mode.GetId() != -1) {
#endif
            return mode;
        }
        return BuildResidentStateMotionMode(mode, 0);
    }

    Class_802A99E4(Resident* actor, const ActionArgs& args)
        : ResidentAction(16, actor), entry(args.entry) {
#ifdef AWL_HOST
        if (!IsActorControlledByEvent(&gEventManager->script, resident->id)) {
#else
        if (!IsActorControlledByEvent(&Field<u8>(gEventManager, 0x60), resident->id)) {
#endif
            ApplyResidentMotionMode(resident, NextMode(), 0);
        }
    }
};

struct Class_802A99AC : ResidentAction {
    virtual ~Class_802A99AC();
    ResidentMode previous;

    Class_802A99AC(Resident* actor, const ActionArgs& args)
#ifdef AWL_HOST
        : ResidentAction(17, actor), previous(*actor) {
#else
        : ResidentAction(17, actor), previous(Field<ResidentMode>(actor, 0x120)) {
#endif
        ApplyResidentMotionMode(resident, CopyResidentMotionMode(&args.mode), 0);
    }
};

#ifdef AWL_HOST
extern "C" {
bool IsResidentMotionFinishedOrHeld(void*);
ResidentAction* ReplaceResidentAction(s32, ResidentAction*, Resident*, const ActionArgs&);

bool FinishResidentActionOverride(Class_802A99E4* self, u32 flags) {
    if (!(flags & 0x800)) {
        Resident* actor = self->resident;
        const ResidentMode& previous = self->entry.entry.data;
        if (previous.mode) ApplyResidentMotionMode(actor, previous, 0);
        ReplaceResidentAction(0, self, actor, ActionArgs());
    }
    return true;
}

bool RestoreResidentMotionAfterOverride(Class_802A99AC* self) {
    Resident* actor = self->resident;
    if (IsResidentMotionFinishedOrHeld(actor)) {
        ApplyResidentMotionMode(actor, self->previous, 0);
        ReplaceResidentAction(0, self, actor, ActionArgs());
    }
    return true;
}
}
#endif

typedef u32 PositionWords[3];

// Copy the three saved coordinates without converting the floating-point values.
union StoredPosition {
    PositionWords bits;
    Vec point;
};

struct Class_802A9598 : ResidentAction {
    virtual ~Class_802A9598();
    ActionEntryData entry;
    Class_802A00C8 path;
    bool done;

    Class_802A9598(Resident* actor, const ActionArgs& args)
        : ResidentAction(18, actor), entry(args.entry), done(false) {
        if (!entry.entry.flag) {
            PlayResidentIndexedMotion(resident, 47, 0);
        }
#ifdef AWL_HOST
        BeginTurnTowardPoint(&path, &gSaveGame->positions[0], &resident->position, &resident->direction);
#else
        const u32* words = Field<PositionWords>(gSaveGame, 0x29C78);
        const u32 x = *words++;
        const u32 y = *words++;
        const u32 z = *words;
        const Vec& direction = Field<Vec>(resident, 0x58);

        StoredPosition saved;
        saved.bits[0] = x;
        saved.bits[1] = y;
        saved.bits[2] = z;
        BeginTurnTowardPoint(&path, &saved.point, &Field<Vec>(resident, 0x4C), &direction);
#endif
    }
};

struct Class_802A9560 : ResidentAction {
    virtual ~Class_802A9560();
    ActionEntryData entry;
    u16 id;
    s32 state;

    Class_802A9560(Resident* actor, const ActionArgs& args)
        : ResidentAction(19, actor), entry(args.entry), id(entry.entry.flag ? entry.entry.id : 0),
          state(0) {
        PlayResidentIndexedMotion(resident, 48, 0);
#ifdef AWL_HOST
        gRuntimeState->field577 = true;
#else
        Field<u8>(gRuntimeState, 0x577) = 1;
#endif
        if (entry.entry.flag) {
#ifdef AWL_HOST
            ActivateEventScript(&gEventManager->script);
#else
            ActivateEventScript(&Field<u8>(gEventManager, 0x60));
#endif
        }
    }
};

struct Class_802A9528 : ResidentAction {
    virtual ~Class_802A9528();
    ActionEntryData entry;

    Class_802A9528(Resident* actor, const ActionArgs& args)
        : ResidentAction(20, actor), entry(args.entry) {}
};

struct Class_802A94F0 : ResidentAction {
    virtual ~Class_802A94F0();
    bool done;
    s32 level;

    explicit Class_802A94F0(Resident* actor) : ResidentAction(21, actor), done(false), level(0) {
        u32 count;
        ResidentSave* save = GetResidentSave(resident);
#ifdef AWL_HOST
        count = gSaveGame->childStats.dailyChildInteractionCount;
        s32 value = save->mood + RandomRange(lbl_80346E10, lbl_80346E14);
#else
        count = Field<u8>(gSaveGame, 0x14ACF);
        s32 value = Field<u8>(save, 7) + RandomRange(lbl_80346E10, lbl_80346E14);
#endif
        level = value >= 25 ? (value >= 75 ? 2 : 1) : 0;
        u32 score = ChangeResidentValue(save, 0, level);
        u32 bonus = count >= 5 ? 1 : 5 - count * 4 / 5;
        u32 gain = score < 10 ? 1 : score * 4 / 90 + 5;
#ifdef AWL_HOST
        SetResidentMood(save, bonus + gain + save->mood);
#else
        SetResidentMood(save, bonus + gain + Field<u8>(save, 7));
#endif
        AttachResidentForCarrying(resident);
        PlayResidentIndexedMotion(resident, 37, 0);
    }
};

struct Class_802A94B8 : ResidentAction {
    virtual ~Class_802A94B8();

    explicit Class_802A94B8(Resident* actor) : ResidentAction(22, actor) {
        PlayResidentIndexedMotion(resident, 38, 0);
#ifdef AWL_HOST
        gRuntimeState->field57C = 0;
#else
        Field<s32>(gRuntimeState, 0x57C) = 0;
#endif
        SetInteractiveChildHoldTicks(resident, 0);
        SetHeldChildStickUpCount(resident, 0);
        SetHeldChildYButtonCount(resident, 0);
        SetHeldChildXButtonCount(resident, 0);
    }
};

struct Class_802A9480 : ResidentAction {
    virtual ~Class_802A9480();
    s32 option;
    s32 state;

    Class_802A9480(Resident* actor, const ActionArgs& args)
        : ResidentAction(23, actor), option(args.option), state(0) {
        switch (option) {
        case 2:
            PlayResidentIndexedMotion(resident, 41, 0);
            break;
        case 1:
            PlayResidentIndexedMotion(resident, 43, 0);
            break;
        case 3:
            PlayResidentIndexedMotion(resident, 42, 0);
            break;
        }
    }
};

struct Class_802A9448 : ResidentAction {
    virtual ~Class_802A9448();
    bool done;

    explicit Class_802A9448(Resident* actor) : ResidentAction(24, actor), done(false) {
        PlayResidentIndexedMotion(resident, 39, 0);
    }
};

struct Class_802A9410 : ResidentAction {
    virtual ~Class_802A9410();
    s32 state;
    ResidentMode previous;

    explicit Class_802A9410(Resident* actor)
#ifdef AWL_HOST
        : ResidentAction(25, actor), state(0), previous(*actor) {
        if (MotionId(previous) == -1) {
#else
        : ResidentAction(25, actor), state(0), previous(Field<ResidentMode>(actor, 0x120)) {
        if (previous.GetId() == -1) {
#endif
            PlayResidentStateMotion(resident, 0, 0);
        }
    }
};

struct Class_802A93D8 : ResidentAction {
    virtual ~Class_802A93D8();
    bool done;

    explicit Class_802A93D8(Resident* actor) : ResidentAction(26, actor), done(false) {
        AttachResidentForCarrying(resident);
    }
};

struct Class_802A93A0 : ResidentAction {
    virtual ~Class_802A93A0();

    explicit Class_802A93A0(Resident* actor) : ResidentAction(27, actor) {
#ifdef AWL_HOST
        gRuntimeState->field580 = 0;
#else
        Field<s32>(gRuntimeState, 0x580) = 0;
#endif
        SetChildCarryTicks(resident, 0);
    }
};

struct Class_802A9368 : ResidentAction {
    virtual ~Class_802A9368();
    bool done;

    explicit Class_802A9368(Resident* actor) : ResidentAction(28, actor), done(false) {
        PlayResidentIndexedMotion(resident, 46, 0);
    }
};

#ifndef AWL_HOST
struct Class_802A9330 : ResidentAction {
    virtual ~Class_802A9330();
    PairData flags;
    s32 state;

    Class_802A9330(Resident* actor, const ActionArgs& args)
        : ResidentAction(29, actor), flags(args.triple.flags), state(-1) {}
};

struct Class_802A92F8 : ResidentAction {
    virtual ~Class_802A92F8();
    PairData flags;
    s32 index;
    s32 state;
    GameTime next;

    Class_802A92F8(Resident* actor, const ActionArgs& args)
        : ResidentAction(30, actor), flags(args.triple.flags), index(0), state(0), next(*gClock) {}
};
#endif

extern "C" ResidentAction* ReplaceResidentAction(s32 type, ResidentAction* storage, Resident* actor,
                                       const ActionArgs& args) {
    storage->~ResidentAction();
    switch (type) {
    case 1:
        return new (storage) Class_802A9A8C(actor);
    case 2:
        return new (storage) Class_802A9690(actor, args);
    case 3:
#ifdef AWL_HOST
        return ConstructResidentWaypoint(storage, actor, args.room.room);
#else
        return new (storage) Class_802A964C(actor, args);
#endif
    case 4:
        return new (storage) Class_802A9608(actor, args);
    case 5:
        return new (storage) Class_802A95D0(actor, args);
    case 6:
#ifdef AWL_HOST
    case 7:
    case 8:
    case 9:
        return ConstructResidentTargetAction(type, storage, actor, args.target);
#else
        return new (storage) Class_802A9974(actor, args);
    case 7:
        return new (storage) Class_802A9918(actor, args);
    case 8:
        return new (storage) Class_802A98BC(actor, args);
    case 9:
        return new (storage) Class_802A9860(actor, args);
#endif
#ifdef AWL_HOST
    case 10:
    case 11:
    case 12:
    case 13:
    case 29:
    case 30:
        return ConstructResidentSequenceAction(type, storage, actor, args);
#else
    case 10:
        return new (storage) Class_802A981C(actor, args);
    case 11:
        return new (storage) Class_802A97C0(actor, args);
    case 12:
        return new (storage) Class_802A9788(actor, args);
    case 13:
        return new (storage) Class_802A96F8(actor, args);
#endif
    case 14:
        return new (storage) Class_802A9A54(actor);
    case 15:
        return new (storage) Class_802A9A1C(actor);
    case 16:
        return new (storage) Class_802A99E4(actor, args);
    case 17:
        return new (storage) Class_802A99AC(actor, args);
    case 18:
        return new (storage) Class_802A9598(actor, args);
    case 19:
        return new (storage) Class_802A9560(actor, args);
    case 20:
        return new (storage) Class_802A9528(actor, args);
    case 21:
        return new (storage) Class_802A94F0(actor);
    case 22:
        return new (storage) Class_802A94B8(actor);
    case 23:
        return new (storage) Class_802A9480(actor, args);
    case 24:
        return new (storage) Class_802A9448(actor);
    case 25:
        return new (storage) Class_802A9410(actor);
    case 26:
        return new (storage) Class_802A93D8(actor);
    case 27:
        return new (storage) Class_802A93A0(actor);
    case 28:
        return new (storage) Class_802A9368(actor);
#ifndef AWL_HOST
    case 29:
        return new (storage) Class_802A9330(actor, args);
    case 30:
        return new (storage) Class_802A92F8(actor, args);
#endif
    default:
        return new (storage) EmptyAction(actor);
    }
}
