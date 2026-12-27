#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/Task.h"
#include "game/RoomActors.h"
#include "game/GameTime.h"

#ifdef AWL_HOST
#include "game/ResidentRoomChange.h"
extern "C" void RestartResidentRouteFromWalk(ResidentWalk* self) {
    RestartResidentRoute(self->resident, self->action);
}

ResidentRoomChange::~ResidentRoomChange() {}

Class_802A9608::~Class_802A9608() {
    resident->flags[3].value = 0;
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

extern "C" void RestartResidentRouteFromWalk(void* self) {
    u8 flags = Field<u8>(self, 0xC);
    s32 id = GetId(self);
    s32 location = Field<s32>(self, 0x18);
    bool third = (flags & 4) != 0;
    RoomActionData data = MakeRoomAction(id, location, flags & 1, third);
    ActionArgs args(data);
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(2, resident + 0x1B8, resident, &args);
}

struct Class_802C11A8 {
    virtual ~Class_802C11A8();
    u8 data[0x84];
};

struct Class_802A00C8 {
    virtual ~Class_802A00C8() {}

    u8 data[0x1C];
};

struct Class_802A9608 : ResidentAction {
    virtual ~Class_802A9608();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Update();
    void Query(void* result);
    u8 data0C[0x18];
    GameTime time;
    Class_802C11A8 state;
    Class_802A00C8 path;
};

Class_802A9608::~Class_802A9608() {
    Field<PriorityMask>(resident, 0x15C)[3].value = 0;
}
#endif
