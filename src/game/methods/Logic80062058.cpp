#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"

inline ScheduleEntry::~ScheduleEntry() {}
inline ResidentSchedule::~ResidentSchedule() {}
inline ScheduleList::~ScheduleList() {}
inline ResidentTraits::~ResidentTraits() {}

struct DefaultRoom {
    DefaultRoom(const DefaultRoom&);

    virtual ~DefaultRoom() {}

    s32 Location() const;
    RoomId Room() const;
    const ResidentLocationData::Home* home;
};

inline Residence::~Residence() {}

#ifdef AWL_HOST
#include "game/ResidentBehavior.h"
#include "game/RuntimeState.h"
typedef ResidentMode ResidentActionState;
#else
struct ResidentActionState {
    s32 type;
    virtual ~ResidentActionState();
    virtual bool Update() = 0;
    virtual bool Finish() = 0;
};

#endif
struct ResidentTravel;

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern u32 lbl_80346CF4, lbl_80346CF8;
#ifndef AWL_HOST
void ConstructIdleResidentMode(ResidentActionState*, Resident*);
void ReplaceResidentMode(s32, ResidentActionState*, Resident*);
GameTime& AddGameTimeMinutes(GameTime*, u32);
#endif
TravelSave* GetResidentSave(Resident*);
void ScheduleResidentDeparture(ResidentTravel*);
void RecordResidentLocation(TravelSave*, s16);
#ifdef AWL_HOST
u8 SetResidentDailySchedule(TravelSave*, u8);
#else
void SetResidentDailySchedule(TravelSave*, s32);
#endif
s32 ChooseUnscheduledResidentLocation(Resident*);
ResidentActionState* GetResidentBehavior(Resident*);
void SyncResidentScheduleToClock(Resident*);
bool AdvanceActiveResidentAction(ResidentActionState*, bool);
bool TestActiveResidentAction(ResidentActionState*);
void ChangeResidentActivity(Resident*, s32);
void AdvanceResidentSchedule(Resident*, s32);
bool ShouldDelayResidentDeparture(ResidentTravel*);
GameTime* SetResidentDepartureTime(TravelSave*, const GameTime&);
}

#ifndef AWL_HOST
static inline ResidentActionState& Action(Resident* resident) {
    return Field<ResidentActionState>(resident, 0x198);
}

struct ResidentTask {
    s32 type;

    ResidentTask(Resident* actor, s32 type) : type(type), resident(actor) {
        ConstructIdleResidentMode(&Action(resident), resident);
    }

    virtual ~ResidentTask() {
        Action(resident).~ResidentActionState();
    }
    virtual s32 Update(u32 events);
    virtual s32 Finish(u32 events);
    virtual s32 Interrupt(u32 events);
    virtual s32 Event(void* event);

    Resident* resident;
};
#endif

struct ResidentTravel : ResidentTask {
    ResidentTravel(Resident* actor, bool resume);
    virtual ~ResidentTravel();
    s32 Update(u32 events);
    s32 Finish(u32 events);
    s32 Event(void* event);
    s32 state;
};

ResidentTravel::~ResidentTravel() {}

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

#ifdef AWL_HOST
ResidentTravel::ResidentTravel(Resident* actor, bool resume) : ResidentTask(2, actor), state(0) {
#else
ResidentTravel::ResidentTravel(Resident* actor, bool resume) : ResidentTask(actor, 2), state(0) {
#endif
    s32 id = resident->id;
    s32 location;
    TravelSave* save = GetResidentSave(resident);
    location = save->location;
    if (!resume) {
        ScheduleResidentDeparture(this);
        RecordResidentLocation(save, location);
        if (id == 36) {
#ifdef AWL_HOST
            if (location == 152 && !gRuntimeState->field3F1) {
                SetResidentDailySchedule(save, 1);
                Start(1);
#else
            void* data = gRuntimeState;
            if (location == 152 && !Field<u8>(data, 0x3F1)) {
                SetResidentDailySchedule(save, 1);
                ReplaceResidentMode(1, &Action(resident), resident);
#endif
                return;
            }
        }
    }
    {
        ResidentSchedule schedule(ScheduleList(id).Get(save->dailySchedule));
        s32 next = 0;
        if (!schedule.Empty()) {
            ScheduleEntry entry(schedule.Entry(save->ScheduleStep() + 1));
            if (!entry.Empty()) {
                next = entry.Location();
            }
        } else {
            DefaultRoom home(Residence(resident->id).Default());
            if (save->departure >= save->sleepTransition &&
                ResidentTraits(id).WakeChance() > Roll(lbl_80346CF4, lbl_80346CF8)) {
                next = location == home.Location() ? 0 : home.Location();
            } else {
                next = ChooseUnscheduledResidentLocation(resident);
                if (!next) {
                    next = home.Location();
                }
            }
        }
        resident->location = next;
    }
#ifdef AWL_HOST
    Start(3);
#else
    ReplaceResidentMode(3, &Action(resident), resident);
#endif
}

extern "C" {
s32 UpdateResidentTravel(ResidentTravel* self, u32 events) {
#ifdef AWL_HOST
    if (!self->Mode().Handle(events) && !(events & 0x800)) {
#else
    if (!Action(self->resident).Update() && !(events & 0x800)) {
#endif
        if (GetResidentBehavior(self->resident)->type != 3) {
            SyncResidentScheduleToClock(self->resident);
            return 0;
        }
        if (self->state == 1) {
#ifdef AWL_HOST
            bool advanced = AdvanceActiveResidentAction(&self->Mode(), self->resident->location == 0);
#else
            bool advanced = AdvanceActiveResidentAction(&Action(self->resident), self->resident->location == 0);
#endif
            s32 state = 1;
            if (advanced) {
                state = 2;
            }
            self->state = state;
        }
    }
    return 0;
}

s32 CheckResidentDeparture(ResidentTravel* self, u32 events) {
    GameClock* clock = gClock;
#ifdef AWL_HOST
    if (!self->Mode().Change(events) && !(events & 0x800)) {
        if (TestActiveResidentAction(&self->Mode())) {
#else
    if (!Action(self->resident).Finish() && !(events & 0x800)) {
        if (TestActiveResidentAction(&Action(self->resident))) {
#endif
            if (self->resident->location == 0) {
                ChangeResidentActivity(self->resident, 1);
            } else {
                AdvanceResidentSchedule(self->resident, self->resident->location);
            }
        } else if (!self->state) {
            TravelSave* save = GetResidentSave(self->resident);
            if (save->departure < *clock) {
                if (!ShouldDelayResidentDeparture(self)) {
                    self->state = 1;
                } else {
                    GameTime time = save->departure;
#ifdef AWL_HOST
                    time.AddMinutes(10);
                    SetResidentDepartureTime(save, time);
#else
                    SetResidentDepartureTime(save, AddGameTimeMinutes(&time, 10));
#endif
                }
            }
        }
    }
    return 0;
}
}
