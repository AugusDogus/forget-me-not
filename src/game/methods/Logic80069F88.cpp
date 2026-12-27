#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentRoute.h"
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
#endif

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

#ifdef AWL_HOST
void RestartResidentRoute(Resident* resident, const RoomAction& action) {
    ActionArgs args(MakeRoomAction(action.id, action.location, action.flags & 1, action.flags & 4));
    ReplaceResidentAction(2, resident->mainStorage, resident, &args);
}

extern "C" void RestartResidentRouteSearch(ResidentRoute* self) {
    RestartResidentRoute(self->resident, self->action);
}
#else
static inline s32 GetId(void* self) {
    return Field<s32>(self, 0x10);
}

extern "C" void RestartResidentRouteSearch(void* self) {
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
