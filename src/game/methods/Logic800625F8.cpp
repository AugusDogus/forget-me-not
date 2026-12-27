#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"

struct ScheduleTime {
    u32 ticks;

    virtual ~ScheduleTime() {}

    ScheduleTime& AddMinutes(u32 minutes);
    u8 operator<(const ScheduleTime&) const;
};

struct Class_802A8E78 {
    virtual ~Class_802A8E78() {}

    const void* entry;
    ScheduleTime At(const ScheduleTime& start) const;
};

struct Class_802A8E90 {
    virtual ~Class_802A8E90() {}

    const void* schedule;
    Class_802A8E90(const Class_802A8E90&);
    bool Empty() const;
    u32 Count() const;
    Class_802A8E78 Entry(u32 index) const;
};

struct Class_802A8E84 {
    explicit Class_802A8E84(s32 id);

    virtual ~Class_802A8E84() {}

    const void* schedules;
    Class_802A8E90 Get(u32 index) const;
};

extern ScheduleTime* gClock;

extern "C" {
extern u32 lbl_80346CFC;
extern u32 lbl_80346D00;
extern u32 lbl_80346D04;
extern u32 lbl_80346D08;
extern u32 lbl_80346D0C;
extern u32 lbl_80346D10;
ResidentSave* GetResidentSave(Resident*);
s32 GetResidentSchedulePhase(Resident*);
ScheduleTime& SetResidentDepartureTime(ResidentSave*, const ScheduleTime&);
u32 GetResidentLocationScore(ResidentSave*, s32);
}

static inline u32 Roll(u32 low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" void ScheduleResidentDeparture(void* self) {
    Resident* resident = Field<Resident*>(self, 8);
    s32 id = resident->id;
    u32 step;
    ResidentSave* save = GetResidentSave(resident);
    u32 index = Field<u8>(save, 0x24);
    step = Field<u8>(save, 0x25);
    Class_802A8E90 schedule(Class_802A8E84(id).Get(index));
    ScheduleTime now = *gClock;

    bool last = !schedule.Empty() ? schedule.Count() <= step + 1 : false;
    if (GetResidentSchedulePhase(Field<Resident*>(self, 8)) == 2 && !last) {
        SetResidentDepartureTime(save, ScheduleTime(now).AddMinutes(20));
    } else if (!schedule.Empty()) {
        SetResidentDepartureTime(save, schedule.Entry(step).At(Field<ScheduleTime>(save, 0x4C)));
    } else if (Field<ScheduleTime>(save, 0x3C) < *gClock) {
        SetResidentDepartureTime(save, ScheduleTime(now).AddMinutes(Roll(lbl_80346CFC, lbl_80346D00)));
    } else {
        u32 value = GetResidentLocationScore(save, save->location);
        u32 scale = Field<u8>(save, 7);
        u32 minimum = lbl_80346D04;
        u32 roll = minimum + NextRandom() % (lbl_80346D08 - minimum + 1);
        u32 delay = (value * scale) * roll * 5 / 2500;
        u32 minutes = delay ? delay : Roll(lbl_80346D0C, lbl_80346D10);
        SetResidentDepartureTime(save, ScheduleTime(now).AddMinutes(minutes));
    }
}
