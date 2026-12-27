#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/IdMapController.h"
#include "game/Location.h"
#include "game/Random.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#include "game/Task.h"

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

struct ResidentActionState {
    s32 type;
    virtual ~ResidentActionState();
    virtual bool Update() = 0;
    virtual bool Finish() = 0;
};

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ResidentTask.h"
extern "C" void SetRouteMap(IdMapController*, s32);
#else
struct MapResource {
    MapResource();

    virtual ~MapResource() {}

    const IdResource* resource;
};

struct MapSelection : MapResource {
    MapSelection(s32 index);

    virtual ~MapSelection() {}

    s32 Location() const;
    s32 map;
};

extern "C" {
void BindRouteMapData(MapResource*, const IdResource*);
void SetRouteMap(MapSelection*, s32);
}

inline MapResource::MapResource() : resource(NULL) {
    BindRouteMapData(this, NULL);
}

inline MapSelection::MapSelection(s32 index) : map(0) {
    SetRouteMap(this, index);
}

struct ResidentStats;

struct ResidentMode {
    ResidentMode(s32 variant, s32 flags);
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};

struct ResidentTask {
    s32 type;

    virtual ~ResidentTask() {
        Field<ResidentActionState>(resident, 0x198).~ResidentActionState();
    }
    virtual s32 Update(u32 events);
    virtual s32 Finish(u32 events);
    virtual s32 Interrupt(u32 events);
    virtual s32 Event(void* event);

    Resident* resident;
};
#endif

struct ResidentSleep : ResidentTask {
    virtual ~ResidentSleep();
    s32 Update(u32 events);
    s32 Finish(u32 events);
    bool syncChild;
    bool started;
    s32 action;
};

extern "C" {
extern u32 lbl_80346C98, lbl_80346C9C;
extern u32 lbl_80346CA0, lbl_80346CA4;
extern u32 lbl_80346CA8, lbl_80346CAC;
extern u32 lbl_80346CB0, lbl_80346CB4;
extern u32 lbl_80346CB8, lbl_80346CBC;
TravelSave* GetResidentSave(Resident*);
#ifdef AWL_HOST
ResidentPlaybackMode MakeResidentStateMotion(s32, s32);
void ApplyResidentMotionMode(Resident*, const ResidentPlaybackMode&, s32);
#else
extern void* gSaveGame;
u32 SetResidentEnergy(TravelSave*, u32);
u32 SetResidentMood(TravelSave*, u32);
void UpdateDailyChildSkills(ResidentStats*);
void ApplyResidentMotionMode(Resident*, const ResidentMode&, s32);
GameTime& AddGameTimeHours(GameTime*, u32);
#endif
void ApplyDailyPartnerAffection(ResidentSleep*);
void ResetDailyResidentRecord(TravelSave*);
bool IsChildPastFirstChapter(Resident*);
void SelectDailyResidentSchedule(ResidentSleep*);
GameTime* SetResidentSleepTransitionTime(TravelSave*, const GameTime&);
void SetResidentModelVariant(Resident*, s32);
#ifdef AWL_HOST
s16 SetResidentLocation(TravelSave*, s16);
#else
s32 SetResidentLocation(TravelSave*, s32);
#endif
void PlaceResidentAtLocation(Resident*, s32);
void SetResidentHeading(Resident*, const Vec&);
}

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

#ifndef AWL_HOST
struct ScheduleTime {
    ScheduleTime(const GameTime& base) : time(base) {}

    GameTime& AddHours(u32 hours) {
        return AddGameTimeHours(&time, hours);
    }

    GameTime time;
};
#endif

ResidentSleep::~ResidentSleep() {
    ResidentTraits traits(resident->id);
    GameClock* clock = gClock;
    s32 id;
    TravelSave* save = GetResidentSave(resident);
    u32 energy = traits.WakeChance() * 10;
    energy *= traits.Scheduled(*clock) ? Roll(lbl_80346C98, lbl_80346C9C)
                                       : Roll(lbl_80346CA0, lbl_80346CA4);
    SetResidentEnergy(save, energy);
    u32 mood = traits.Baseline() - save->energy / 5000;
    switch (gWeather->State()) {
    case 0:
    case 1:
        mood *= Roll(lbl_80346CA8, lbl_80346CAC);
        break;
    case 3:
    case 5:
        mood *= Roll(lbl_80346CB0, lbl_80346CB4);
        break;
    default:
        mood *= Roll(lbl_80346CB8, lbl_80346CBC);
        break;
    }
    SetResidentMood(save, mood / 10);
    ApplyDailyPartnerAffection(this);
    ResetDailyResidentRecord(save);
    if (IsChildPastFirstChapter(resident)) {
#ifdef AWL_HOST
        UpdateDailyChildSkills(&gSaveGame->childStats);
#else
        UpdateDailyChildSkills(&Field<ResidentStats>(gSaveGame, 0x14A68));
#endif
    }
    SelectDailyResidentSchedule(this);
    {
        ResidentSchedule schedule(ScheduleList(resident->id).Get(save->dailySchedule));
        if (!schedule.Empty()) {
            SetResidentSleepTransitionTime(save, ScheduleEntry(schedule.Entry(schedule.Count() - 1))
                                  .At(save->scheduleStart));
        } else {
#ifdef AWL_HOST
            GameTime next(*clock);
            next.AddHours(14);
            SetResidentSleepTransitionTime(save, next);
#else
            SetResidentSleepTransitionTime(save, ScheduleTime(*clock).AddHours(14));
#endif
        }
    }
    id = resident->id;
    DefaultRoom home(Residence(id).Default());
#ifdef AWL_HOST
    IdMapController map = {};
    SetRouteMap(&map, MapForRoom(home.Room(), &resident->position));
    s32 spouse = gSaveGame->spouse;
#else
    MapSelection map(MapForRoom(home.Room(), &Field<Vec>(resident, 0x4C)));
    s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
    clock->Chapter();
#ifdef AWL_HOST
    if (id == 1 || (id >= 2 && id <= 4 && id == spouse)) {
        SetResidentModelVariant(resident, -1);
        ApplyResidentMotionMode(resident, MakeResidentStateMotion(0, 0), 1);
    } else {
        resident->object.enabled = true;
        resident->flags[2].value = 0;
    }
#else
    switch (id) {
    case 1:
        SetResidentModelVariant(resident, -1);
        ApplyResidentMotionMode(resident, ResidentMode(0, 0), 1);
        break;
    case 2:
    case 3:
    case 4:
        if (id == spouse) {
            SetResidentModelVariant(resident, -1);
            ApplyResidentMotionMode(resident, ResidentMode(0, 0), 1);
            break;
        }
    default:
        Field<bool>(resident, 0xD4) = true;
        Field<PriorityMask>(resident, 0x15C)[2].value = 0;
        break;
    }
#endif
    SetResidentLocation(GetResidentSave(resident), home.Location());
    PlaceResidentAtLocation(resident, home.Location());
    SetResidentHeading(resident, unitZ);
}
