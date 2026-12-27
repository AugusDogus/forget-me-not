#include "game/ResidentInteractions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/Location.h"
#include "game/RoomGroup.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

inline ResidentTraits::~ResidentTraits() {}

extern "C" {
#ifdef AWL_HOST
const s32* GetResidentActivity(const Resident*);
#else
extern void* gSaveGame;
#endif

u32 GetResidentRouteTimerLimit(const Resident* self) {
    s32 id = self->id;
    return id == 1 ? static_cast<u32>(300.0f * (ResidentTraits(id).Modifier() + 100) / 100.0f)
                   : 300;
}

s32 GetResidentTargetKind(const Resident* self) {
    s32 id = self->id;
    if (id == 1) {
        u32 chapter = gClock->Chapter();
        s32 value = 15;
        if (chapter <= 1) {
            value = 14;
        }
        return value;
    }
#ifdef AWL_HOST
    if (id != gSaveGame->spouse && *GetResidentActivity(self) == 1) {
#else
    if (id != Field<s32>(gSaveGame, 0x27E54) && Field<s32>(self, 0x178) == 1) {
#endif
        return 53;
    }
    return 16;
}
}

struct DefaultRoom {
    DefaultRoom(const DefaultRoom&);

    virtual ~DefaultRoom() {}

    bool IsRoom(s32 room) const;
    RoomId Room() const;
    const ResidentLocationData::Home* home;
};

inline Residence::~Residence() {}

extern "C" {
bool IsEligibleResidentRoomPartner(Resident*, bool, s32);
bool IsLastResidentLeavingHomeRoom(const RoomId&, s32, s32, s32);
bool IsLastResidentLeavingHomeGroup(const RoomGroup&, s32, s32, s32);

static inline bool UsesRoomGroup(s32 room) {
    switch (room) {
    case 18:
    case 19:
    case 33:
    case 34:
    case 35:
    case 36:
    case 43:
    case 44:
        return true;
    default:
        return false;
    }
}

s32 FindResidentRoomPartner(Resident* self, bool skipRoom, s32 other) {
    DefaultRoom home(Residence(self->id).Default());
    if (home.IsRoom(1)) {
        return -1;
    }
    if (!skipRoom) {
        s32 room = self->room;
        s32 destination = RoomForMap(MapForLocation(self->location));
        if (UsesRoomGroup(room)) {
            if (!IsLastResidentLeavingHomeGroup(RoomGroup(home.Room()), room, self->id, destination)) {
                return -1;
            }
        } else {
            const RoomId homeRoom = home.Room();
            if (!IsLastResidentLeavingHomeRoom(homeRoom, room, self->id, destination)) {
                return -1;
            }
        }
    }
    if (other == -1) {
        for (u32 i = 0; i < sizeof(partnerSearchOrder) / sizeof(partnerSearchOrder[0]); ++i) {
            s32 candidate = partnerSearchOrder[i];
            if (candidate != self->id && IsEligibleResidentRoomPartner(self, skipRoom, candidate)) {
                return candidate;
            }
        }
        return -1;
    }
    return IsEligibleResidentRoomPartner(self, skipRoom, other) ? other : -1;
}
}
