#include "game/Field.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"
#include "game/FrameEvents.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
extern "C" void ChangeResidentActivity(Resident*, s32);
#else
struct SavedPositions {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};

#endif

extern "C" {
#ifndef AWL_HOST
extern SavedPositions* gSaveGame;
#endif

void SetResidentHeading(Resident* self, const Vec& heading) {
#ifdef AWL_HOST
    self->direction = heading;
    gSaveGame->directions[self->id] = heading;
#else
    CopyVector(&Field<Vec>(self, 0x58), &heading);
    SavedPositions* save = gSaveGame;
    s32 id = self->id;
    save->headings[id].x = heading.x;
    save->headings[id].y = heading.y;
    save->headings[id].z = heading.z;
#endif
}

bool IsActorNearResident(const Resident* self, s32 other) {
#ifdef AWL_HOST
    if (other < 0 || other >= 65) return false;
    SaveGame* save = gSaveGame;
#else
    SavedPositions* save = gSaveGame;
#endif
    if (other != -1 && save->rooms[other] == self->room) {
        const Vec& saved = save->positions[other];
        Vec target = saved;
#ifdef AWL_HOST
        Vec current = self->position;
#else
        Vec current = Field<Vec>(self, 0x4C);
#endif
        current.y = 0.0f;
        target.y = 0.0f;
        return PSVECSquareDistance(&target, &current) <= 4.0f;
    }
    return false;
}
}

inline ScheduleEntry::~ScheduleEntry() {}
inline ResidentSchedule::~ResidentSchedule() {}
inline ScheduleList::~ScheduleList() {}

struct DefaultLocation {
    virtual ~DefaultLocation() {}

    s32 Location() const;
    const ResidentLocationData::Home* home;
};

struct ResidentLocations {
    explicit ResidentLocations(s32 id);

    virtual ~ResidentLocations() {}

    DefaultLocation Default() const;
    const ResidentLocationData::Home* home;
    const ResidentLocationData::List* locations;
};

extern "C" {
TravelSave* GetResidentSave(Resident*);
#ifdef AWL_HOST
const s32* GetResidentActivity(Resident*);
#else
const s32* GetResidentActivity(const Resident*);
#endif
s32 ChooseUnscheduledResidentLocation(Resident*);
#ifndef AWL_HOST
s32* ReplaceResidentTask(s32, void*, Resident*);
s8 SetSavedResidentTaskType(TravelSave*, s32);
u8 SetResidentScheduleStep(TravelSave*, u32);
s32 SetResidentLocation(TravelSave*, s32);
#else
u8 SetResidentScheduleStep(TravelSave*, u8);
s16 SetResidentLocation(TravelSave*, s16);
#endif

static inline void UpdateAction(Resident* self) {
#ifdef AWL_HOST
    ChangeResidentActivity(self, 3);
#else
    s32* action = ReplaceResidentTask(3, &Field<u8>(self, 0x178), self);
    SetSavedResidentTaskType(GetResidentSave(self), *action);
#endif
}

static inline u32 DailySchedule(const TravelSave* save) {
    return save->dailySchedule;
}

static inline const GameTime& ScheduleStart(const TravelSave* save) {
    return save->scheduleStart;
}

static inline u8 ScheduleExpired(const TravelSave* save, const GameTime& now) {
    return save->sleepTransition < now;
}

void AdvanceResidentSchedule(Resident* self, s32 location) {
    TravelSave* save = GetResidentSave(self);
    ResidentSchedule schedule(ScheduleList(self->id).Get(DailySchedule(save)));
    u32 index = save->ScheduleStep();
    u8 expired = ScheduleExpired(save, *gClock);
    if (!schedule.Empty()) {
        index = expired ? schedule.Count() - 1 : index + 1;
        ScheduleEntry entry(schedule.Entry(index));
        if (!entry.Empty()) {
            SetResidentScheduleStep(save, index);
            self->location = SetResidentLocation(save, entry.Location());
        }
    } else {
        SetResidentScheduleStep(save, index + 1);
        s32 fallback = ResidentLocations(self->id).Default().Location();
        bool useDefault = location == 0 || expired;
        self->location = SetResidentLocation(save, useDefault ? fallback : location);
    }
    UpdateAction(self);
}

void SyncResidentScheduleToClock(Resident* self) {
    const GameTime* now;
    TravelSave* save = GetResidentSave(self);
    now = gClock;
    ResidentSchedule schedule(ScheduleList(self->id).Get(DailySchedule(save)));
    if (!schedule.Empty()) {
        u32 count = schedule.Count();
        u32 index = count - 1;
        GameTime start = ScheduleStart(save);
        for (u32 i = 0; i < count; ++i) {
            ScheduleEntry entry(schedule.Entry(i));
            GameTime time = entry.At(start);
            if (time > *now) {
                index = i;
                break;
            }
        }
        SetResidentScheduleStep(save, index);
        SetResidentLocation(save, schedule.Entry(index).Location());
    } else {
        SetResidentLocation(save, ChooseUnscheduledResidentLocation(self));
    }
    UpdateAction(self);
}

s32 GetResidentSchedulePhase(Resident* self) {
    TravelSave* save = GetResidentSave(self);
    ResidentSchedule schedule(ScheduleList(self->id).Get(DailySchedule(save)));
    if (!schedule.Empty()) {
        s32 action = *GetResidentActivity(self);
        bool early = action == 3 || action == 6;
        u32 index = save->ScheduleStep();
#ifdef AWL_HOST
        if (index >= schedule.Count()) return 0;
#endif
        GameTime now = *gClock;
        GameTime base = ScheduleStart(save);
        GameTime previous = base;
        if (!schedule.Entry(index - 1).Empty()) {
            previous = schedule.Entry(index - 1).At(base);
        }
        GameTime start = schedule.Entry(index).Start(base);
        GameTime end = schedule.Entry(index).At(base);
        u8 before = early ? now <= previous : now <= start;
        u8 during = early ? now <= start : now <= end;
        s32 result;
        if (!before) {
            result = 0;
            if (!during) {
                result = 2;
            }
        } else {
            result = 1;
        }
        return result;
    }
    return 0;
}
}

struct ItemGroups;

extern "C" {
extern ItemGroups* gItemGroups;
#ifdef AWL_HOST
u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, TargetId*, Vec*, Vec*, s32*, s32, u32, const Vec*, const Vec*,
#else
u8 FindNearestActorTarget(ItemGroups*, s32*, s32*, void*, Vec*, Vec*, s32*, s32, u32, const Vec*, const Vec*,
#endif
               f32, f32, f32);
s32 ResolveActorSlot(s32);

s32 FindResidentInteractionTarget(const Resident* self) {
    s32 actor = 0;
    if (FindNearestActorTarget(gItemGroups, &actor, NULL, NULL, NULL, NULL, NULL,
#ifdef AWL_HOST
                    self->group, 0, &self->position, &self->direction, 2.443461f, 0.3f, 2.0f)) {
#else
                    Field<s32>(Field<void*>(self, 0x14), 0xC), 0, &Field<Vec>(self, 0x4C),
                    &Field<Vec>(self, 0x58), 2.443461f, 0.3f, 2.0f)) {
#endif
        return ResolveActorSlot(actor);
    }
    return -1;
}
}

#ifdef AWL_HOST
typedef ResidentPlaybackMode ResidentMode;
#else
struct ResidentMode {
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};
#endif

extern "C" {
void ApplyResidentMotionMode(Resident*, const ResidentMode&, s32);
ResidentMode BuildResidentStateMotionMode(const ResidentMode&, s32);
ResidentMode BuildResidentModeWithSpeed(const ResidentMode&, f32);

void PlayResidentStateMotion(Resident* self, s32 variant, s32 flags) {
#ifdef AWL_HOST
    ApplyResidentMotionMode(self, BuildResidentStateMotionMode(*self, variant), flags);
#else
    ApplyResidentMotionMode(self, BuildResidentStateMotionMode(Field<ResidentMode>(self, 0x120), variant), flags);
#endif
}

void PlayResidentStateMotionAtSpeed(Resident* self, s32 variant, s32 flags, f32 time) {
#ifdef AWL_HOST
    ApplyResidentMotionMode(self, BuildResidentModeWithSpeed(BuildResidentStateMotionMode(*self, variant), time),
#else
    ApplyResidentMotionMode(self, BuildResidentModeWithSpeed(BuildResidentStateMotionMode(Field<ResidentMode>(self, 0x120), variant), time),
#endif
                flags);
}
}
