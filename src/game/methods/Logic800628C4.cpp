#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Random.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentTask.h"
#include "game/ResidentTraits.h"
inline ResidentTraits::~ResidentTraits() {}
#else
struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

struct Class_802A8E9C {
    explicit Class_802A8E9C(s32 location);

    virtual ~Class_802A8E9C() {}

    const void* record;
};

#endif

extern "C" {
ResidentSave* GetResidentSave(Resident*);
u32 GetResidentLocationScore(ResidentSave*, s32);
#ifdef AWL_HOST
s32 ReadThirdResidentTraitScore(const ResidentTraits*);
#else
u32 ReadThirdResidentTraitScore(const Class_802A8E0C*);
bool TestResidentLocationFlag(const Class_802A8E9C*, const u32*);
extern u32 lbl_80346D14;
#endif
extern u32 lbl_80346D18;
extern u32 lbl_80346D1C;
extern u32 lbl_80346D20;
extern u32 lbl_80346D24;
extern u32 lbl_80346D28;
extern u32 lbl_80346D2C;
extern u32 lbl_80346D30;
extern u32 lbl_80346D34;
extern u32 lbl_80346D38;
extern u32 lbl_80346D3C;
extern u32 lbl_80346D40;
extern u32 lbl_80346D44;
extern u32 lbl_80346D48;
extern u32 lbl_80346D4C;
extern u32 lbl_80346D50;
}

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline u32 Roll(const u32& high) {
    return NextRandom() % (high + 1);
}

static inline s32 GetActorId(const Resident* actor) {
    return actor->id;
}

#ifdef AWL_HOST
extern "C" bool ShouldDelayResidentDeparture(ResidentTask* self) {
    Resident* actor = self->resident;
    const s32 id = actor->id;
    ResidentSave* save = GetResidentSave(actor);
    const ResidentTraits profile(id);
    const u32 score = ReadThirdResidentTraitScore(&profile);
    if (!actor->location) {
        if (id == 1) return gClock->Chapter() > 1 && score <= Roll(lbl_80346D48);
        return score <= Roll(lbl_80346D4C) && save->energy <= Roll(lbl_80346D50);
    }
    if (save->location < 0 || save->location >= 194) return false;
    if (residentLocations[save->location].profileFlags[0] & ResidentLocationData::Outside) {
        const s32 weather = gWeather->State();
        const bool selected = id == 1 ? NextRandom() % 100 < 20
                                      : save->energy < Roll(lbl_80346D18, lbl_80346D1C);
        return weather != 3 && weather != 5 && save->mood >= Roll(lbl_80346D20, lbl_80346D24) &&
               score < Roll(lbl_80346D28, lbl_80346D2C) && selected;
    }
    return GetResidentLocationScore(save, save->location) >= Roll(lbl_80346D30, lbl_80346D34) &&
           score < Roll(lbl_80346D38, lbl_80346D3C) && save->mood < Roll(lbl_80346D40, lbl_80346D44);
}
#else
extern "C" bool ShouldDelayResidentDeparture(void* self) {
    s32 id;
    Resident* resident = Field<Resident*>(self, 8);
    id = GetActorId(resident);
    ResidentSave* save = GetResidentSave(resident);
    Class_802A8E0C profile(id);

    if (Field<Resident*>(self, 8)->location != 0) {
        bool special;
        {
            Class_802A8E9C location(save->location);
            special = TestResidentLocationFlag(&location, &lbl_80346D14);
        }
        if (special) {
            int weather = gWeather->State();
            bool selected = id == 1 ? NextRandom() % 100 < 20
                                    : Field<u32>(save, 8) < Roll(lbl_80346D18, lbl_80346D1C);
            return (((weather != 3 && weather != 5) &&
                     Field<u8>(save, 7) >= Roll(lbl_80346D20, lbl_80346D24)) &&
                    ReadThirdResidentTraitScore(&profile) < Roll(lbl_80346D28, lbl_80346D2C)) &&
                   selected;
        }
        return (GetResidentLocationScore(save, save->location) >= Roll(lbl_80346D30, lbl_80346D34) &&
                ReadThirdResidentTraitScore(&profile) < Roll(lbl_80346D38, lbl_80346D3C)) &&
               Field<u8>(save, 7) < Roll(lbl_80346D40, lbl_80346D44);
    }
    if (id == 1) {
        return gClock->Chapter() <= 1 ? false : ReadThirdResidentTraitScore(&profile) <= Roll(lbl_80346D48);
    }
    return ReadThirdResidentTraitScore(&profile) <= Roll(lbl_80346D4C) && Field<u32>(save, 8) <= Roll(lbl_80346D50);
}
#endif
