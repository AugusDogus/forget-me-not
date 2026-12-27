#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Random.h"
#include "game/RoomActors.h"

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

extern "C" {
ResidentSave* GetResidentSave(Resident*);
u32 GetResidentLocationScore(ResidentSave*, s32);
u32 ReadThirdResidentTraitScore(const Class_802A8E0C*);
bool TestResidentLocationFlag(const Class_802A8E9C*, const u32*);
extern u32 lbl_80346D14;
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
