#include "dolphin/types.h"

struct ResourceArchive;
struct ArchiveManager;

extern "C" {
extern ArchiveManager* lbl_80349210;
s32 UnmountResourceDirectory(ArchiveManager*, ResourceArchive*);
bool MountResourceDirectory(ArchiveManager*, ResourceArchive*);
void CloseResourceArchive(ResourceArchive*);
bool LoadResourceArchive(ResourceArchive*, const char*);
void ClosePathDataArchive(ResourceArchive*);

void LoadPathDataArchive(ResourceArchive* archive) {
    ClosePathDataArchive(archive);
    LoadResourceArchive(archive, "PathData.arc");
    MountResourceDirectory(lbl_80349210, archive);
}

void ClosePathDataArchive(ResourceArchive* archive) {
    UnmountResourceDirectory(lbl_80349210, archive);
    CloseResourceArchive(archive);
}
}

#include "dolphin/mtx.h"
#include "game/RecordPlayerSelection.h"
#include "game/ResidentMotion.h"
#include "game/ResidentTraits.h"
#include "game/ScheduleController.h"
#include "game/ChildStats.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/EraseManager.h"
#include "game/ResidentRecordView.h"
typedef EraseManager EraseView;
#else
struct EraseView : Task {
    Vec local[5];
    Vec world[5];
    f32 distance;
    bool checkTarget;
    Vec target;
    s32 actor;
    s32 mode;
};
#endif

struct EraseFade {
    u32 field00;
    s32 level;
};

struct AnimalActors;

#ifdef AWL_HOST
#include "game/RecordPlayer.h"
#else
struct RecordPlayer {
    RecordPlayerSelection* selection;
    u16 archive;
    u8* buffer;
};
#endif

struct DefaultRoom {
    virtual ~DefaultRoom();
    const ResidentLocationData::Home* home;
};

#ifdef AWL_HOST
typedef ResidentRecordView<ResidentSchedules::Day> ScheduleDay;
typedef ResidentRecordView<ResidentSchedules::Visit> ScheduleVisit;
typedef ResidentRecordView<ResidentLocationData::Home> ResidentHome;
typedef ResidentRecordView<ResidentLocationData::List> LocationList;
#else
struct LocationList;
#endif

struct MotionSchedule {
    virtual ~MotionSchedule();
    const ResidentMotion::Schedule* schedule;
};

extern "C" {
void __dl__FPv(void*);
void __dla__FPv(void*);
s32 GetAnimalIdForActor(AnimalActors*, s32);
u32 GetPreviousScheduleEvent(const ScheduleEvents*);
void DisableRecordPlayback(RecordPlayer*);
bool LoadSelectedRecordArchive(RecordPlayer*);
void ReleaseRecordArchive(RecordPlayer*);
s32 FindStaticActorSlot(s32, s32);
ResidentSchedule* InitResidentScheduleDay(ResidentSchedule*, const ResidentSchedules::Day*);
ScheduleEntry* InitResidentScheduleVisit(ScheduleEntry*, const ResidentSchedules::Visit*);
LocationList* InitResidentLocationList(LocationList*, const ResidentLocationData::List*);
DefaultRoom* InitResidentHome(DefaultRoom*, const ResidentLocationData::Home*);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
extern AnimalActors* gAnimalActors;
extern RecordPlayer* gRecordPlayer;
extern TaskManager* gTasksAlias;
extern s32 starTwinkleFrame;

EraseView* SetEraseTargetActor(EraseView* self, s32 actor) {
    self->actor = actor;
    self->mode = 2;
    return self;
}

s32 QueueEraseManagerUpdate(Task* self) {
    RegisterUpdateTask(*gTasksAlias, self, 5);
    return 0;
}

bool IsEraseFadeInactive(const EraseFade* self) {
    return self->level <= 0;
}

s32 QueueStarDraw(Task* self) {
    starTwinkleFrame = (starTwinkleFrame + 1) % 120;
    RegisterDrawTask(*gTasksAlias, self, 0x1002);
    return 0;
}

s32 QueuePlantDraw(Task* self) {
    RegisterDrawTask(*gTasksAlias, self, 0x3001);
    return 0;
}

void InitializeChildSchedule(ScheduleController* self, const GameTime& time) {
    SelectSeasonalChildChoices(self, time);
    InitializeScheduleEvents(&self->state, time);
}

s32 GetScheduleEventMessageId(const ScheduleController* self) {
    return GetPreviousScheduleEvent(&self->state);
}

void InitializeScheduleEvents(ScheduleEvents* self, const GameTime& time) {
    ResolveActiveScheduleEvent(self, time);
    ChooseHalfSeasonEvent(self, time);
}

}

u32 ChildStats::FarmingAbility() const {
    return GetChildSkillAbility(this, Farming);
}

u32 ChildStats::RanchingAbility() const {
    return GetChildSkillAbility(this, Ranching);
}

u32 ChildStats::ArtAbility() const {
    return GetChildSkillAbility(this, Art);
}

u32 ChildStats::MusicAbility() const {
    return GetChildSkillAbility(this, Music);
}

u32 ChildStats::AthleticsAbility() const {
    return GetChildSkillAbility(this, Athletics);
}

u32 ChildStats::ScholarshipInterest() const {
    return GetChildSkillInterest(this, Scholarship);
}

u32 ChildStats::RanchingInterest() const {
    return GetChildSkillInterest(this, Ranching);
}

u32 ChildStats::ArtInterest() const {
    return GetChildSkillInterest(this, Art);
}

u32 ChildStats::MusicInterest() const {
    return GetChildSkillInterest(this, Music);
}

u32 ChildStats::AthleticsInterest() const {
    return GetChildSkillInterest(this, Athletics);
}

extern "C" {
RecordPlayer* DestroyRecordPlayer(RecordPlayer* self, s16 freeStorage) {
    if (self) {
        DisableRecordPlayback(self);
        ReleaseRecordArchive(self);
        __dla__FPv(self->buffer);
        if (self) {
            gRecordPlayer = NULL;
        }
        if (freeStorage > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

void EnableRecordPlayback(RecordPlayer* self) {
    self->selection->enabled = true;
    LoadSelectedRecordArchive(self);
}

s32 ResolveActorSlot(s32 actor) {
    s32 slot = FindStaticActorSlot(actor, -1);
    if (slot == -1) {
        slot = GetAnimalIdForActor(gAnimalActors, actor);
    }
    return slot;
}

s32 UsesLowInteractionCamera(s32 actor, u32 chapter) {
    if (static_cast<u32>(actor - 32) <= 1 || actor == 34) {
        return 1;
    }
    if (actor == 13 && chapter == 0) {
        return 1;
    }
    if (actor == 1 && chapter == 1) {
        return 1;
    }
    return 0;
}

#ifdef AWL_HOST
// The native C++ callers return these views by value. On ARM64 the
// compiler passes the result in x8, separate from the explicit arguments.
ScheduleDay GetResidentScheduleDay(const ScheduleList* self, u32 index) {
    const ResidentSchedules::Schedule* schedule = self->schedule;
    return ScheduleDay(schedule->count > index ? &schedule->days[index] : NULL);
}
#else
void GetResidentScheduleDay(ResidentSchedule* result, ScheduleList* self, u32 index) {
    const ResidentSchedules::Schedule* schedule = self->schedule;
    const ResidentSchedules::Day* day = schedule->count > index ? &schedule->days[index] : NULL;
    InitResidentScheduleDay(result, day);
}
#endif

bool MatchesResidentScheduleChapter(const ResidentSchedule* self, s32 chapter) {
    return (self->day->chapters & static_cast<u8>(1 << chapter)) != 0;
}

bool HasResidentScheduleFlag(const ResidentSchedule* self, s32 bit) {
    return (self->day->flags & static_cast<u16>(1 << bit)) != 0;
}

#ifdef AWL_HOST
ScheduleVisit GetResidentScheduleVisit(const ResidentSchedule* self, u32 index) {
    const ResidentSchedules::Day* day = self->day;
    return ScheduleVisit(day->count > index ? &day->visits[index] : NULL);
}
#else
void GetResidentScheduleVisit(ScheduleEntry* result, ResidentSchedule* self, u32 index) {
    const ResidentSchedules::Day* day = self->day;
    const ResidentSchedules::Visit* visit = day->count > index ? &day->visits[index] : NULL;
    InitResidentScheduleVisit(result, visit);
}
#endif

s32 GetResidentVisitLocation(const ScheduleEntry* self) {
    return self->visit->location;
}

#ifdef AWL_HOST
ResidentHome GetResidentHome(const Residence* self) {
    return ResidentHome(self->home);
}

LocationList GetResidentLocationList(const Residence* self) {
    return LocationList(self->locations);
}
#else
void GetResidentHome(DefaultRoom* result, Residence* self) {
    InitResidentHome(result, self->home);
}

void GetResidentLocationList(LocationList* result, Residence* self) {
    InitResidentLocationList(result, self->locations);
}
#endif

bool IsResidentHomeRoom(const DefaultRoom* self, s32 room) {
    return self->home->room == room;
}

s32 GetResidentMotionRuleCount(const MotionSchedule* self) {
    if (self->schedule) {
        return self->schedule->count;
    }
    return 0;
}
}
