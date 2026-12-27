#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapContacts.h"
#include "game/Random.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#include "game/Task.h"
#include "game/TextureBlocks.h"

inline WakeTime::~WakeTime() {}

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/ResidentTask.h"
#include "game/SaveGame.h"
#else
extern WakeTime* gClock;
#endif

struct ResidentMode {
#ifdef AWL_HOST
    ResidentMode(s32 v, s32 f) : mode(1), variant(v), time(0.0f), flags(f) {}
#else
    ResidentMode(s32 variant, s32 flags);
#endif
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};

inline ResidentTraits::~ResidentTraits() {}

struct DefaultRoom {
    DefaultRoom(const DefaultRoom&);

    virtual ~DefaultRoom() {}

    s32 Location() const;
    RoomId Room() const;
    const ResidentLocationData::Home* home;
};

inline Residence::~Residence() {}

static const Vec defaultBed = {0.0f, 0.0f, 0.0f};
static const Vec earlyBed = {-3.1f, 0.0f, -3.2f};
static const Vec laterBed = {-3.1f, 0.0f, -6.2f};
static const s8 childStyle[6][3] = {{13, 14, 15}, {13, 14, 15}, {16, 17, 18},
                                    {19, 20, 21}, {19, 20, 21}, {19, 20, 21}};
static const Vec spouseBed = {-2.9f, 0.0f, -7.0f};

extern "C" {
void* __memcpy(void*, const void*, u32);
extern const s8 lbl_8034A458[2][3];
extern u32 lbl_80346C78, lbl_80346C7C, lbl_80346C80, lbl_80346C84;
extern u32 lbl_80346C88, lbl_80346C8C, lbl_80346C90, lbl_80346C94;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
void ConstructIdleResidentMode(void*, Resident*);
void ReplaceResidentMode(s32, void*, Resident*);
SleepSave* GetResidentSave(Resident*);
#ifdef AWL_HOST
u8 IsGameTimeUnset(const GameTime*);
GameTime* SetResidentSleepTransitionTime(SleepSave*, const GameTime&);
#else
u8 IsGameTimeUnset(const WakeTime*);
WakeTime* SetResidentSleepTransitionTime(SleepSave*, const WakeTime&);
#endif
void MarkResidentGreeted(SleepSave*);
void SetResidentRoomAndPosition(Resident*, s32, const Vec&, bool);
void SetResidentHeading(Resident*, const Vec&);
void SetResidentModelVariant(Resident*, s32);
void ApplyResidentMotionMode(Resident*, const ResidentMode&, s32);
void ClearChildRoomEvent(Resident*);
void PlaceResidentAtLocation(Resident*, s32);
}

#ifndef AWL_HOST
struct ResidentTask {
    s32 type;

    ResidentTask(Resident* actor, s32 type) : type(type), resident(actor) {
        ConstructIdleResidentMode(&Field<u8>(resident, 0x198), resident);
    }

    virtual ~ResidentTask();
    Resident* resident;
};
#endif

struct ResidentSleep : ResidentTask {
    ResidentSleep(Resident* actor, bool resume);
    virtual ~ResidentSleep();
    bool syncChild;
    bool started;
    s32 action;
};

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline const Vec& CopyPosition(Vec& dest, const Vec& src) {
    __memcpy(&dest, &src, sizeof(Vec));
    return dest;
}

static inline Vec BedPosition(const Vec& position) {
    return position;
}

ResidentSleep::ResidentSleep(Resident* actor, bool resume)
#ifdef AWL_HOST
    : ResidentTask(1, actor), syncChild(false), started(false), action(-1) {
#else
    : ResidentTask(actor, 1), syncChild(false), started(false), action(-1) {
#endif
    SleepSave* save = GetResidentSave(resident);
    if (!resume) {
        s32 id = resident->id;
        ResidentTraits traits(id);
#ifdef AWL_HOST
        GameClock* clock = gClock;
#else
        WakeTime* clock = Singleton<WakeTime, &gClock>::Instance();
#endif
        u32 hour = traits.WakeHour();
        if (!IsGameTimeUnset(&save->sleepTransition)) {
            WakeTime afterEight = *clock;
            afterEight.AddHours(8);
            WakeTime wake =
                WakeTime(clock->Chapter(), clock->YearInChapter(), clock->Season(), 0, 0, 0, 0);
            wake.AddDays(clock->Hour() >= hour ? clock->Day() + 1 : clock->Day());
            wake.AddHours(hour);
            WakeTime latest = wake;
            latest.AddHours(4);
#ifdef AWL_HOST
            if (id != gSaveGame->spouse && id != 1) {
#else
            if (id != Field<s32>(gSaveGame, 0x27E54) && id != 1) {
#endif
                afterEight.AddSeconds(NextRandom() % (lbl_80346C78 + 1));
                wake.AddSeconds(NextRandom() % (lbl_80346C7C + 1));
                latest.AddSeconds(NextRandom() % (lbl_80346C80 + 1));
            }
            u32 chance = NextRandom() % (lbl_80346C84 + 1);
            if (traits.WakeChance() >= chance) {
                SetResidentSleepTransitionTime(save, wake);
            } else {
                SetResidentSleepTransitionTime(save, afterEight >= latest ? latest : afterEight);
            }
        } else {
            SetResidentSleepTransitionTime(save, WakeTime(clock->Chapter(), clock->YearInChapter(), clock->Season(),
                                       clock->Day(), hour, 0, Roll(lbl_80346C88, lbl_80346C8C)));
        }
        if (id == 35) {
            WakeTime saved = save->sleepTransition;
            if (saved.Season() != 3) {
                SetResidentSleepTransitionTime(save, WakeTime(saved.Chapter(), saved.YearInChapter(), 3, 0, hour, 0,
                                           Roll(lbl_80346C90, lbl_80346C94)));
            }
        }
        MarkResidentGreeted(save);
    }
    s32 id = resident->id;
#ifdef AWL_HOST
    s32 spouse = gSaveGame->spouse;
#else
    s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
    s32 chapter = gClock->Chapter();
    switch (id) {
    case 1:
        if (chapter == 1) {
            Residence home(id);
            Vec point;
            SetResidentRoomAndPosition(resident, home.Default().Room(), CopyPosition(point, earlyBed), true);
        } else {
            Residence home(id);
            Vec point;
            SetResidentRoomAndPosition(resident, home.Default().Room(), CopyPosition(point, laterBed), true);
        }
        SetResidentHeading(resident, unitZ);
        SetResidentModelVariant(resident, childStyle[chapter][spouse != 4 ? (spouse == 3 ? 1 : 0) : 2]);
        ApplyResidentMotionMode(resident, ResidentMode(0, 24), 0);
        ClearChildRoomEvent(resident);
        break;
    case 2:
    case 3:
    case 4:
        if (id == spouse) {
            syncChild = chapter == 1;
            s32 age = chapter >= 3 ? 1 : 0;
            SetResidentModelVariant(resident, lbl_8034A458[age][id != 4 ? (id == 3 ? 1 : 0) : 2]);
            ApplyResidentMotionMode(resident, ResidentMode(0, 24), 0);
            SetResidentRoomAndPosition(resident, Residence(id).Default().Room(), BedPosition(spouseBed), true);
            SetResidentHeading(resident, unitZ);
            break;
        }
    default:
        DefaultRoom home(Residence(id).Default());
#ifdef AWL_HOST
        resident->object.enabled = false;
        resident->flags[2].Set();
#else
        Field<bool>(resident, 0xD4) = false;
        Field<PriorityMask>(resident, 0x15C)[2].Set();
#endif
        PlaceResidentAtLocation(resident, home.Location());
        break;
    }
#ifdef AWL_HOST
    actor->contact.Remove();
    Start(1);
#else
    Field<MapContact>(actor, 0xF8).Remove();
    ReplaceResidentMode(1, &Field<u8>(resident, 0x198), resident);
#endif
}
