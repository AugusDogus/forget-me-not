#include "game/RoomGroup.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

s8 households[][4] = {
    {-1, -1, -1, -1},
    {0, -1, -1, -1},
    {7, -1, -1, -1},
    {22, 23, -1, -1},
    {21, -1, -1, -1},
    {19, -1, -1, -1},
    {20, -1, -1, -1},
    {27, 3, -1, -1},
    {24, 25, 26, 4},
    {17, -1, -1, -1},
    {8, 9, 10, -1},
    {12, 11, 13, -1},
    {15, 14, 16, -1},
    {17, 18, -1, -1},
    {31, -1, -1, -1},
    {6, 28, -1, -1},
    {32, 33, 34, -1},
    {30, 29, 2, -1},
    {0, 1, 2, -1},
    {0, 1, 3, -1},
    {0, 1, 4, -1},
    {27, -1, -1, -1},
    {24, 25, 26, -1},
    {29, 30, -1, -1},
};

s16 groupRooms01[4] = {3, 4, 5, 6};
s16 groupRooms02[2] = {7};
s16 groupRooms03[2] = {8};
s16 groupRooms04[2] = {9};
s16 groupRooms05[2] = {10};
s16 groupRooms06[2] = {11};
s16 groupRooms07[2] = {12};
s16 groupRooms08[2] = {13};
s16 groupRooms09[2] = {14};
s16 groupRooms10[2] = {15};
s16 groupRooms11[2] = {16};
s16 groupRooms12[2] = {17};
s16 groupRooms13[2] = {18, 19};
s16 groupRooms14[6] = {20, 21, 22, 23, 24, 25};
s16 groupRooms15[2] = {26};
s16 groupRooms16[6] = {27, 28, 29, 30, 31, 32};
s16 groupRooms17[2] = {33, 34};
s16 groupRooms18[2] = {35, 36};
s16 groupRooms19[2] = {37};
s16 groupRooms20[2] = {38};
s16 groupRooms21[2] = {39};
s16 groupRooms22[2] = {40};
s16 groupRooms23[2] = {41};
s16 groupRooms24[2] = {42};
s16 groupRooms25[2] = {43, 44};

RoomGroupRecord roomGroups[] = {
    {0x00000000, 3, 0, 0, NULL},
    {0x0A980783, 3, 1, 4, groupRooms01},
    {0x0AA3088B, 3, 0, 1, groupRooms02},
    {0x0B5E083C, 3, 0, 1, groupRooms03},
    {0x0B930776, 3, 0, 1, groupRooms04},
    {0x0A5B0839, 3, 0, 1, groupRooms05},
    {0x0A5B0878, 3, 0, 1, groupRooms06},
    {0x0AAC0814, 3, 0, 1, groupRooms07},
    {0x0A680923, 0, 2, 1, groupRooms08},
    {0x0640031C, 3, 3, 1, groupRooms09},
    {0x04A103E4, 1, 4, 1, groupRooms10},
    {0x06E905AB, 3, 5, 1, groupRooms11},
    {0x06380938, 0, 6, 1, groupRooms12},
    {0x08DE0598, 0, 7, 2, groupRooms13},
    {0x08DE0833, 0, 8, 6, groupRooms14},
    {0x07980D91, 1, 9, 1, groupRooms15},
    {0x0E3C030C, 1, 10, 6, groupRooms16},
    {0x098603FE, 1, 11, 2, groupRooms17},
    {0x097E0469, 1, 12, 2, groupRooms18},
    {0x099B054B, 1, 13, 1, groupRooms19},
    {0x099B054B, 1, 14, 1, groupRooms20},
    {0x11800D34, 1, 15, 1, groupRooms21},
    {0x10F10DDB, 2, 0, 1, groupRooms22},
    {0x11790760, 3, 16, 1, groupRooms23},
    {0x09F10DC9, 3, 0, 1, groupRooms24},
    {0x0A240E46, 0, 17, 2, groupRooms25},
};

RoomGroup::RoomGroup(s32 id) : id(0), data(NULL), actors(NULL) {
    Set(id);
}

RoomGroup::RoomGroup(RoomId room) : data(NULL), actors(NULL) {
    for (u32 i = 0; i < 26; ++i) {
        const RoomGroupRecord& record = roomGroups[i];
        for (s32 j = 0; j < record.count; ++j) {
            if (record.rooms[j] == room) {
                Set(i);
                return;
            }
        }
    }
    Set(0);
}

void RoomGroup::Set(s32 group) {
    id = group;
    data = &roomGroups[group];
    actors = households[Household(data->household)];
}

s32 RoomGroup::MainRoom() const {
    return Room(0);
}

bool RoomGroup::IsMainRoom(s32 room) const {
    return Room(0) == room;
}

u32 RoomGroup::RoomCount() const {
    return data->count;
}

s32 RoomGroup::Room(u32 index) const {
    if (index < RoomCount()) {
        return data->rooms[index];
    }
    return 0;
}

bool RoomGroup::Contains(s32 room) const {
    u32 n = RoomCount();
    for (u32 i = 0; i < n; ++i) {
        if (room == Room(i)) {
            return true;
        }
    }
    return false;
}

u32 RoomGroup::Count() const {
    u32 n = 0;
    for (u32 i = 0; i < 4; ++i) {
        if (actors[i] != -1) {
            ++n;
        }
    }
    return n;
}

s32 RoomGroup::Member(u32 index) const {
    if (index < 4) {
        return actors[index];
    }
    return -1;
}

u8 RoomGroup::HasMember(s32 actor) const {
    if (actor != -1) {
        for (u32 i = 0; i < 4; ++i) {
            if (actor == Member(i)) {
                return true;
            }
        }
    }
    return false;
}

static const Vec roomOrigin = {0.0f, 0.0f, 0.0f};

static inline Vec UnpackPosition(Vec v, f32 z, f32 x) {
    v.x = x / 16.0f;
    v.z = z / 16.0f;
    return v;
}

// Coordinates are signed fixed point, with four fractional bits.
Vec RoomGroup::Position() const {
    const u32& packed = data->position;
    Vec point = UnpackPosition(roomOrigin, static_cast<s16>(packed & 0xFFFF),
                               static_cast<s16>(packed >> 16));
    return point;
}

Vec RoomGroup::Direction() const {
    switch (data->direction) {
    case 0:
        return axisEast;
    case 1:
        return axisWest;
    case 2:
        return axisNorth;
    default:
        return axisSouth;
    }
}

s32 RoomGroup::Household(s32 id) {
    bool married = gClock->Chapter() >= 1;
#ifdef AWL_HOST
    s32 spouse = gSaveGame->spouse;
#else
    s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
    switch (id) {
    case 1:
        if (married) {
            if (spouse == 2) {
                return 18;
            }
            if (spouse == 3) {
                return 19;
            }
            if (spouse == 4) {
                return 20;
            }
        }
        break;
    case 7:
        if (married && spouse == 3) {
            return 21;
        }
        break;
    case 8:
        if (married && spouse == 4) {
            return 22;
        }
        break;
    case 17:
        if (married && spouse == 2) {
            return 23;
        }
        break;
    }
    return id;
}
