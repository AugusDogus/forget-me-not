#include "game/Field.h"
#include "game/Room.h"
#include "game/RoomActors.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/ResidentRoomChange.h"
extern "C" void RestartResidentRouteFromRoomEntry(ResidentRoomEntry* self) {
    self->Restart();
}
#else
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
    RoomAction room;
    s32 unused;

    explicit ActionArgs(const RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }
};

extern "C" {
extern RoomActionData emptyResidentRoomAction;
extern const u8 residentScheduledRouteFlag;
extern const u8 residentPresetRouteFlag;
void* ReplaceResidentAction(s32, void*, void*, void*);
}

static inline RoomActionData MakeRoomAction(s32 id, s32 location, s32 first, u32 third) {
    RoomActionData data = emptyResidentRoomAction;
    u32 flags = 0;
    if (first) {
        flags |= residentScheduledRouteFlag;
    }
    if (third) {
        flags |= residentPresetRouteFlag;
    }
    data.action.flags = flags;
    data.action.id = id;
    data.action.target = -1;
    data.action.location = location;
    return data;
}

static inline s32 GetId(void* self) {
    return Field<s32>(self, 0x10);
}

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
}

static inline s32 Link(s32 index) {
    const MapChangePoint& point = MapChangePoint(index);
    return point.record->link;
}

extern "C" void RestartResidentRouteFromRoomEntry(void* self) {
    s32 state = Field<s32>(self, 0x1C);
    if (state != 0 && state != 4) {
        s32 object = MapChangePoint(Link(Field<s32>(self, 0x14))).ObjectId();
        s32 sender = ResolveEventActorId(Field<Resident*>(self, 8)->id);
        SendActorMessage(ChangeEvent(sender, 0x2F, object));
        SendActorMessage(ChangeEvent(sender, 0x1B, object));
    }
    u8 flags = Field<u8>(self, 0xC);
    s32 id = GetId(self);
    s32 location = Field<s32>(self, 0x18);
    bool third = (flags & 4) != 0;
    RoomActionData data = MakeRoomAction(id, location, flags & 1, third);
    ActionArgs args(data);
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(2, resident + 0x1B8, resident, &args);
}
#endif
