#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

struct TravelProfile {
    explicit TravelProfile(s32 id);

    virtual ~TravelProfile() {}

    u32 WeatherScore() const;
    u32 ScheduleScore() const;

    s32 id;
    const u8* data;
};

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
#endif
extern u32 lbl_80346C18;
extern u32 lbl_80346C1C;
extern const u8 lbl_8034A3F4[4];
ResidentSave* GetResidentSave(const Resident*);
bool HasResidentLocation(ResidentSave*, s32);
s32 GetResidentSchedulePhase(const Resident*);
s32 ChooseResidentActorTargetLocation(const Resident*);
s32 ChooseNearbyResidentMapLocation(const Resident*);

static inline s32 NearbyLocation(const Resident* self) {
    ResidentSave* save = GetResidentSave(self);
#ifdef AWL_HOST
    if (gRuntimeState->field3F1 && !HasResidentLocation(save, 0x98) && self->room == 1) {
        Vec current = self->position;
        Vec target = gSaveGame->positions[0];
#else
    if (Field<u8>(gRuntimeState, 0x3F1) && !HasResidentLocation(save, 0x98) && self->room == 1) {
        Vec current = Field<Vec>(self, 0x4C);
        Vec target = Field<Vec>(gSaveGame, 0x29C78);
#endif
        current.y = 0.0f;
        target.y = 0.0f;
        if (PSVECSquareDistance(&target, &current) < 100.0f) {
            return 0x98;
        }
    }
    return 0;
}

static inline u32 Roll(u32 limit) {
    return NextRandom() % (limit + 1);
}

static inline bool CanTravel(s32 id, s32 stage) {
    s32 weather = gWeather->State();
    TravelProfile profile(id);
    if (weather == 3 || weather == 5) {
#ifdef AWL_HOST
        u32 value = SavedResident(gSaveGame, id)->mood;
#else
        u32 value = Field<u8>(SavedResident(gSaveGame, id), 7);
#endif
        u32 low = lbl_80346C18;
        u32 roll = low + NextRandom() % (lbl_80346C1C - low + 1);
        if (value + profile.WeatherScore() < roll) {
            return false;
        }
    }
    u32 limit = lbl_8034A3F4[stage];
    if (limit && profile.ScheduleScore() >= Roll(limit)) {
        return false;
    }
    return true;
}

s32 ChooseResidentDetour(const Resident* self) {
    s32 result = NearbyLocation(self);
    if (result == 0) {
        s32 stage = GetResidentSchedulePhase(self);
        if (CanTravel(self->id, stage)) {
            result = ChooseResidentActorTargetLocation(self);
            if (!result) {
                result = ChooseNearbyResidentMapLocation(self);
            }
        }
    }
    return result;
}
}
