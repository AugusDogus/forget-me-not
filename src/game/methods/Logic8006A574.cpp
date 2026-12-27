#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"
#include "game/IdMapController.h"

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

extern "C" {
extern const RoomActionData emptyResidentRoomAction;
extern const u8 residentScheduledRouteFlag;
extern const u8 lbl_8034A4D5;
extern const u32 lbl_8034A4FC;
u32 CopyRoutePositions(void*, Vec*, u32);
void ResetRouteSearch(void*);
}

static inline RoomActionData MakeRoomAction(s32 id, s32 target, s32 location, s32 first,
                                            bool second) {
    RoomActionData data = emptyResidentRoomAction;
    u32 flags = 0;
    if (first) {
        flags |= residentScheduledRouteFlag;
    }
    if (second) {
        flags |= lbl_8034A4D5;
    }
    data.action.flags = flags;
    data.action.id = id;
    data.action.target = target;
    data.action.location = location;
    return data;
}

extern "C" RoomActionData PrepareResidentPathAction(u8* self) {
    if (!(Field<u8>(self, 0xC) & 4)) {
        s32 target = -1;
        bool more = false;
        if (Field<s32>(self, 0x30) == -1) {
            more = Field<u32>(self, 0x98) > lbl_8034A4FC;
            Vec* points = &Field<Vec>(Field<Resident*>(self, 8), 0x358);
            u32 count = CopyRoutePositions(self + 0x6C, points, lbl_8034A4FC);
            Resident* actor = Field<Resident*>(self, 8);
            Field<u32>(actor, 0x148) = count;
            if (Field<u32>(actor, 0x148) == 0) {
                CopyVector(points, &Field<Vec>(Field<Resident*>(self, 8), 0x4C));
                points->y = 0.0f;
                Field<u32>(Field<Resident*>(self, 8), 0x148) = 1;
            }
            ResetRouteSearch(self + 0x6C);
            target = Field<IdMapController>(self, 0x38).ValueForKey(Field<s32>(self, 0x20));
        }
        s32 id = Field<s32>(self, 0x10);
        s32 location = Field<s32>(self, 0x18);
        return MakeRoomAction(id, target, location, Field<u8>(self, 0xC) & 1, more);
    }
    return Field<RoomActionData>(self, 0xC);
}

extern "C" {
void SetResidentPresetRouteActive(Resident*, s32, s32);
void SetResidentMotionState(Resident*, s32);
void EndResidentLookAt(Resident*);
}

struct Class_802C11A8 {
    virtual ~Class_802C11A8();
};

struct Class_802A964C : ResidentAction {
    virtual ~Class_802A964C();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Update();
    s32 Event(void* event);
    bool Busy();
    void Query(void* result);
    u8 flags;
    u8 data0D[0x17];
    Class_802C11A8 state;
};

Class_802A964C::~Class_802A964C() {
    s32 id = resident->id;
    if (flags & 4) {
        SetResidentPresetRouteActive(resident, id != 13 ? 1 : 0, 0);
    }
    switch (id) {
    case 1:
    case 11:
    case 14:
        SetResidentMotionState(resident, 0);
        break;
    }
    EndResidentLookAt(resident);
}
