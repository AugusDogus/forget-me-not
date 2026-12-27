#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/Task.h"

#ifdef AWL_HOST
typedef RoomActors ResidentMasks;
#else
struct ResidentMask : BitMask<5> {
    PriorityBit operator[](u32 index);
};

struct ResidentMasks : RoomActors {
    u32 flags[7];
    ResidentMask mask;
};
#endif

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
struct ResidentChapterSave;
extern "C" ResidentChapterSave* gSaveGame;

struct ResidentChapterSave : Singleton<ResidentChapterSave, &gSaveGame> {
    u8 prefix[0x14A68];
    u8 skills[];
};
#endif

extern "C" {
ResidentSave* GetResidentSave(Resident*);
const s32* GetResidentBehaviorType(Resident*);
#ifndef AWL_HOST
void UpdateChildSkillsForChapter(void*, u32);
#endif
void ResetChapterResidentRecord(ResidentSave*, u32);
void ResetResidentLookAt(Resident*);
bool CanPlayResidentSpeechMotion(Resident*);
bool CanUseResidentDialogueActions(Resident*);

bool CheckResident9MapSound(RoomActors* self) {
    Resident* resident = self->residents[9];
    if (resident && *GetResidentBehaviorType(resident) == 3) {
        s32 location = GetResidentSave(resident)->location;
        return location == 116 || location == 127;
    }
    return false;
}

void InitializeChapterResidents(RoomActors*, u32 chapter) {
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
    UpdateChildSkillsForChapter(&save->childStats, chapter);
#else
    ResidentChapterSave* save = ResidentChapterSave::Instance();
    UpdateChildSkillsForChapter(save->skills, chapter);
#endif
    for (s32 slot = 1; slot < 34; ++slot)
        ResetChapterResidentRecord(SavedResident(save, RoomActors::ActorId(slot)), chapter);
}

void ClearResidentLookTarget(RoomActors* self, s32 actor) {
    Resident* resident = self->residents[RoomActors::Slot(actor)];
    if (resident)
        ResetResidentLookAt(resident);
}

bool TryReserveResidentRoute(ResidentMasks* self, s32 actor) {
    s32 i;
    u32 count = 0;
    s32 slot = RoomActors::Slot(actor);
    for (i = 0; i < 34; ++i) {
        if (slot != i && self->mask.Get(i))
            ++count;
    }
    if (count < 1) {
        self->mask[RoomActors::Slot(actor)].value = 1;
        return true;
    }
    return false;
}

void ReleaseResidentRouteReservation(ResidentMasks* self, s32 actor) {
    self->mask[RoomActors::Slot(actor)].value = 0;
}

bool CanAnimateResidentDialogue(RoomActors* self, s32 actor) {
    Resident* resident = self->residents[RoomActors::Slot(actor)];
    return resident ? CanPlayResidentSpeechMotion(resident) : false;
}

bool CanStartResidentDialogue(RoomActors* self, s32 actor) {
    Resident* resident = self->residents[RoomActors::Slot(actor)];
    return resident ? CanUseResidentDialogueActions(resident) : false;
}

s32 GetResidentActionState(RoomActors* self, s32 actor) {
    Resident* resident = self->residents[RoomActors::Slot(actor)];
    return resident ? resident->state : 0;
}

s32 GetResidentExpression(RoomActors* self, s32 actor) {
    Resident* resident = self->residents[RoomActors::Slot(actor)];
    return resident ? Field<s32>(resident, 0x12C) : 0;
}
}

struct ResidentAction {
    s32 state;
    virtual ~ResidentAction();
    virtual void Reset();
    virtual void Update(u32 flags);
    virtual bool Advance(u32 flags);
};

struct DefaultLocation {
    virtual ~DefaultLocation() {}

    s32 Location() const;
    const void* entry;
};

struct ResidentLocations {
    explicit ResidentLocations(s32 id);

    virtual ~ResidentLocations() {}

    DefaultLocation Default() const;
    const void* primary;
    const void* locations;
};

extern "C" {
ResidentAction* GetResidentTask(Resident*);
ResidentAction* GetResidentMainAction(Resident*);
ResidentAction* GetResidentPriorityAction(Resident*);
GameTime* SetResidentSleepTransitionTime(ResidentSave*, const GameTime&);
s16 SetResidentLocation(ResidentSave*, s32);
void ChangeResidentActivity(Resident*, s32);

void FinishResidentActionsForSceneExit(ResidentMasks* self) {
    Resident* resident;
    s32 i;
    for (s32 slot = 0; slot < 34; ++slot) {
        resident = self->residents[slot];
        if (resident) {
            ResidentAction* action = GetResidentMainAction(resident);
            if (action->state == 4 || action->state == 5) {
                GetResidentPriorityAction(resident)->Advance(0);
                action->Advance(0x2000);
            }
        }
    }
    for (i = 0; i < 34; ++i) {
        resident = self->residents[i];
        if (resident) {
            ResidentAction* mode = GetResidentTask(resident);
            if (mode->state == 3 || mode->state == 6) {
                ResidentAction* action = GetResidentMainAction(resident);
                if (action->Advance(0) && action->state != 4) {
                    GetResidentPriorityAction(resident)->Advance(0);
                    mode->Update(0);
                }
            }
        }
    }
    for (i = 0; i < 34; ++i) {
        if (self->residents[i] && self->mask[i].value != 0) {
            ResidentAction* action = GetResidentMainAction(self->residents[i]);
            GetResidentPriorityAction(self->residents[i])->Advance(0);
            while (action->state == 2 || self->mask[i].value != 0) {
                action->Update(0);
                action->Advance(0);
            }
            break;
        }
    }
}

static inline void SetBedtime(ResidentSave* save, u32 chapter, u32 year, u32 season, u32 day) {
    GameTime time;
    time.Set(chapter, year, season, day, 23, 0, 0);
    SetResidentSleepTransitionTime(save, time);
}

static inline void SetDefault(ResidentSave* save) {
    SetResidentLocation(save, ResidentLocations(4).Default().Location());
}

void SetResident4Bedtime(RoomActors* self) {
    if (self->residents[4]) {
        GameTime now = *gClock;
        Resident* resident = self->residents[4];
        ResidentSave* save = GetResidentSave(resident);
        SetBedtime(save, now.Chapter(), now.YearInChapter(), now.Season(), now.Day());
        SetDefault(save);
#ifdef AWL_HOST
        resident->object.enabled = true;
#else
        Field<bool>(resident, 0xD4) = true;
#endif
        ChangeResidentActivity(resident, 3);
    }
}
}
