#include "dolphin/mtx.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame SavedActors;
#else
namespace {
struct SavedActors {
    u8 field00[0x27E54];
    s32 spouse;
    u8 field27E58[0x29C78 - 0x27E58];
    Vec positions[65];
    u8 field29F84[0x30C];
    s32 rooms[65];
};
} // namespace
#endif

extern "C" {
#ifndef AWL_HOST
extern SavedActors* gSaveGame;
#endif

s32 householdActors[3] = {-1, 0, 1};
u8 nearbyActorIds[16] = {49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64};

u8 lbl_802F32E0[72];
extern const f32 lbl_8034A9F0;

s32 FindNearbyHouseholdActor(void*, s32 room, const Vec* position) {
    SavedActors* save = gSaveGame;
    householdActors[0] = save->spouse;
    s32 id;
    s32 result = -1;
    for (u32 i = 0; i < 3; ++i) {
        id = householdActors[i];
        if (id != -1 && room == save->rooms[id]) {
            f32 distance = PSVECSquareDistance(position, &save->positions[id]);
            if (distance < 25.0f && distance > 9.0f && distance < lbl_8034A9F0) {
                result = id;
            }
        }
    }
    return result;
}

s32 ChooseNearbyAnimalTarget(void*, s32 room, const Vec* position) {
    u8* next;
    u8* ids = nearbyActorIds;
    next = lbl_802F32E0;
    SavedActors* save = gSaveGame;
    s32 id;
    s32 count = 0;
    for (u32 i = 0; i < 16; ++i) {
        id = ids[i];
        if (room == save->rooms[id]) {
            f32 distance = PSVECSquareDistance(position, &save->positions[id]);
            if (distance < 25.0f) {
                next[count] = id;
                ++count;
            }
        }
    }
    if (count == 0) {
        return -1;
    }
    return lbl_802F32E0[NextRandom() % count];
}
}
