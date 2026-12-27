#include "game/Field.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"

void* operator new(size_t, void*);

struct ActionData {
    s32 kind;
    s32 values[3];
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

struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

union RoomActionData {
    RoomAction action;
    u32 words[4];
};

struct ActionArgs {
    s32 type;

    union {
        RoomAction room;
        ActionTarget target;
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }
};

struct ResidentAction {
    s32 type;
    virtual ~ResidentAction();
    virtual bool Finished();
    virtual bool Handle(u32);
    virtual bool Change(u32);
    virtual bool Interrupt(u32);
    virtual s32 Status();
    virtual void Update();
    virtual s32 Event(void*);
    virtual bool Test();
    virtual bool Ready();
    virtual bool Busy();
    virtual void Query(void*) = 0;

    Resident* resident;

    ResidentAction(s32 kind, Resident* actor) : type(kind), resident(actor) {}
};

struct EmptyAction : ResidentAction {
    EmptyAction(Resident* actor) : ResidentAction(0, actor) {}

    virtual ~EmptyAction();
    bool Finished();
    bool Change(u32);
    void Query(void*);
};

extern "C" {
extern const ActionData defaultResidentActionData;
extern RoomActionData emptyResidentRoomAction;
extern const ActionTargetData emptyResidentActionTarget;
ResidentSave* GetResidentSave(Resident*);
ResidentAction* GetResidentMainAction(Resident*);
ResidentAction* GetResidentPriorityAction(Resident*);
ResidentAction* GetResidentSecondaryAction(Resident*);
ResidentAction* ReplaceResidentAction(s32, void*, Resident*, const ActionArgs&);
s32 ResolveLocationTargetActor(s32, s32, const Vec*);
}

static inline RoomActionData MakeRoomAction(s32 location) {
    RoomActionData value = emptyResidentRoomAction;
    value.action.flags = 0;
    value.action.id = -1;
    value.action.target = -1;
    value.action.location = location;
    return value;
}

static inline ActionTargetData MakeTarget(s32 id) {
    ActionTargetData value = emptyResidentActionTarget;
    value.target.id = id;
    value.target.flags = 0;
    value.target.data = defaultResidentActionData;
    return value;
}

static inline void* MainSlot(Resident* resident) {
    return &Field<u8>(resident, 0x1B8);
}

static inline void InitAction(void* slot, Resident* resident) {
    new (slot) EmptyAction(resident);
}

struct ResidentMode {
    s32 type;

    virtual ~ResidentMode() {
        GetResidentMainAction(resident)->~ResidentAction();
        GetResidentSecondaryAction(resident)->~ResidentAction();
        GetResidentPriorityAction(resident)->~ResidentAction();
    }

    virtual bool Handle(u32);
    virtual bool Change(u32);
    virtual bool Interrupt(u32);
    virtual s32 Event(void*);
    Resident* resident;

    ResidentMode(s32 kind, Resident* actor) : type(kind), resident(actor) {
        InitAction(MainSlot(resident), resident);
        InitAction(&Field<u8>(resident, 0x2D8), resident);
        InitAction(&Field<u8>(resident, 0x2B8), resident);
    }

    const Vec* Position() const {
        return &Field<Vec>(resident, 0x4C);
    }

    s32 Room() const {
        return resident->room;
    }

    void Start(s32 id) {
        ActionArgs args;
        ReplaceResidentAction(id, MainSlot(resident), resident, args);
    }
};

struct IdleMode : ResidentMode {
    IdleMode(Resident* actor) : ResidentMode(0, actor) {
        Start(0);
    }

    virtual ~IdleMode();
    bool Handle(u32);
    bool Change(u32);
    bool Interrupt(u32);
    s32 Event(void*);
};

template <int Kind, int Action> struct PresetMode : ResidentMode {
    PresetMode(Resident* actor) : ResidentMode(Kind, actor) {
        ActionArgs args;
        ReplaceResidentAction(Action, MainSlot(resident), resident, args);
    }

    virtual ~PresetMode();
};

struct RoomMode : ResidentMode {
    RoomMode(Resident* actor) : ResidentMode(2, actor) {
        void* slot = MainSlot(resident);
        ResidentSave* save = GetResidentSave(resident);
        RoomActionData data = MakeRoomAction(save->location);
        ActionArgs args(data);
        ReplaceResidentAction(2, slot, resident, args);
    }

    virtual ~RoomMode();
};

struct ScheduleMode : ResidentMode {
    ScheduleMode(Resident*);
    virtual ~ScheduleMode();
    bool restore;
    s32 saved;
};

struct TargetMode : ResidentMode {
    TargetMode(Resident* actor) : ResidentMode(4, actor) {
        const Vec* point = Position();
        s32 room = Room();
        ResidentSave* save = GetResidentSave(resident);
        s32 id = ResolveLocationTargetActor(save->location, room, point);
        void* slot = MainSlot(resident);
        ActionTargetData data = MakeTarget(id);
        ActionArgs args(data);
        ReplaceResidentAction(6, slot, resident, args);
    }

    virtual ~TargetMode();
};

extern "C" ResidentMode* ReplaceResidentMode(s32 mode, ResidentMode* storage, Resident* actor) {
    storage->~ResidentMode();
    switch (mode) {
    case 1:
        return new (storage) PresetMode<1, 1>(actor);
    case 2:
        return new (storage) RoomMode(actor);
    case 3:
        return new (storage) ScheduleMode(actor);
    case 4:
        return new (storage) TargetMode(actor);
    case 5:
        return new (storage) PresetMode<5, 21>(actor);
    case 6:
        return new (storage) PresetMode<6, 26>(actor);
    default:
        return new (storage) IdleMode(actor);
    }
}

template <int Kind, int Action> PresetMode<Kind, Action>::~PresetMode() {}

template struct PresetMode<1, 1>;
template struct PresetMode<5, 21>;
template struct PresetMode<6, 26>;

TargetMode::~TargetMode() {}

RoomMode::~RoomMode() {}

IdleMode::~IdleMode() {}
