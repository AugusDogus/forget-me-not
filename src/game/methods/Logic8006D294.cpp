#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/Room.h"
#include "game/RoomActors.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/ResidentChild.h"
#include "game/ResidentRoomChange.h"
extern "C" bool ProcessResidentRoomEntryEvents(ResidentRoomEntry* self, u32 flags) {
    return self->ProcessDoorEvents(flags);
}
#else
struct ChangeEvent {
    s32 sender;
    s32 type;
    s32 command;
    s32 state;
    s32 actor;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ChangeEvent(s32 source, s32 kind, s32 id)
        : sender(source), type(kind), command(0), state(0), actor(id), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~ChangeEvent() {}
};

extern "C" {
s32 SendActorMessage(const ChangeEvent&);
s32 ResolveEventActorId(s32 id);
void SetResidentPosition(Resident*, const Vec*, s32);
}

static inline s32 Link(s32 index) {
    const MapChangePoint& point = MapChangePoint(index);
    return point.record->link;
}

extern "C" s32 ProcessResidentRoomEntryEvents(void* self, u32 flags) {
    s32 object = MapChangePoint(Link(Field<s32>(self, 0x14))).ObjectId();
    s32 sender = ResolveEventActorId(Field<Resident*>(self, 8)->id);
    s32& state = Field<s32>(self, 0x1C);
    switch (state) {
    case 0:
        if (flags & 0x600) {
            state = 4;
            break;
        }
        switch (SendActorMessage(ChangeEvent(sender, 0x2E, object))) {
        case 0:
        case 1: {
            state = 1;
            GameTime& time = Field<GameTime>(self, 0x20);
            time = *gClock;
            time.AddSeconds(90);
            Field<PriorityMask>(Field<Resident*>(self, 8), 0x15C)[2].value = 0;
            return 1;
        }
        case 4:
            SetResidentPosition(Field<Resident*>(self, 8), &Field<Vec>(self, 0xA4), 1);
            state = 4;
            return 1;
        case 2:
        case 3:
            return 0;
        }
    case 3:
        SendActorMessage(ChangeEvent(sender, 0x2F, object));
        SendActorMessage(ChangeEvent(sender, 0x1B, object));
        state = 4;
        break;
    }
    return 0;
}
#endif
#ifdef AWL_HOST
struct Class_802A9598 : ChildTurnAction {
    virtual ~Class_802A9598();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9598::~Class_802A9598() {}

extern "C" void* ReplaceResidentAction(s32, void*, void*, void*);

void ChildWaitEntry::Start(Resident* child, s32 action) const {
    ChildWaitArgs args = {6, *this};
    ReplaceResidentAction(action, child->secondaryStorage, child, &args);
}

extern "C" s32 TryFinishChildTurnToPlayer(ChildTurnAction* self) {
    if (!self->entry.resume || self->turn.step != 0.0f) return 0;
    self->entry.Start(self->resident, 19);
    return 1;
}
#else
struct Class_802A00C8 {
    virtual ~Class_802A00C8() {}

    u8 data[0x1C];
};

struct Class_802A9598 : ResidentAction {
    virtual ~Class_802A9598();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
    u8 data0C[0x14];
    Class_802A00C8 path;
};

Class_802A9598::~Class_802A9598() {}

struct ActionData {
    s32 kind;
    s32 values[3];
};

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
    ActionEntry entry;

    explicit ActionArgs(const ActionEntryData& data) : type(6) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);

static inline ActionEntryData MakeEntry(void* self) {
    return Field<ActionEntryData>(self, 0xC);
}

s32 TryFinishChildTurnToPlayer(void* self) {
    if (Field<u8>(self, 0xC) && Field<f32>(self, 0x3C) == 0.0f) {
        ActionArgs args(MakeEntry(self));
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(19, resident + 0x2D8, resident, &args);
        return 1;
    }
    return 0;
}
}
#endif
