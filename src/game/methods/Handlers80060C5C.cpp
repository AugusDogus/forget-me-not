#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/ResidentBehavior.h"
#include "game/ResidentTarget.h"
#else
struct ResidentMode {
    s32 type;
    virtual ~ResidentMode();
    virtual bool Handle(u32 flags);
    virtual bool Change(u32 flags);
    virtual bool Interrupt(u32 flags);
    virtual s32 Event(void* event);
    Resident* resident;
};

struct ResidentTask {
    s32 type;
    virtual ~ResidentTask();
    Resident* resident;

    ResidentMode& Mode() {
        return Field<ResidentMode>(resident, 0x198);
    }
};
#endif

struct ResidentSleep : ResidentTask {
    bool syncChild;
    bool started;
    s32 action;
};

struct ResidentTravel : ResidentTask {
    s32 state;
};

struct ResidentTimedVisit : ResidentTask {
    s32 state;
};

#ifndef AWL_HOST
struct ResidentTargetAction : ResidentAction {
    u8 field0C[0x40 - 0xC];
    bool active;
};
#endif

struct ChildPutDown : ResidentAction {
    bool started;
};

#ifdef AWL_HOST
#include "game/AnimalData.h"
#else
struct AnimalData;
struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;

    virtual bool Sick() const = 0;
    virtual u8 State() const = 0;
    virtual s32 Affection() const = 0;
};
#endif

extern "C" {
ResidentSave* FindSavedResident(void*, s32);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime&);
void ChangeResidentActivity(Resident*, s32);
void AdvanceResidentSchedule(Resident*, s32);
void SyncResidentScheduleToClock(Resident*);
s32 ChooseUnscheduledResidentLocation(Resident*);
void PlayResidentStateMotion(Resident*, s32, s32);
bool CanPlayResidentSpeechMotion(Resident*);
bool IsResidentMotionFinishedOrHeld(Resident*);
ResidentSave* GetResidentSave(Resident*);
s32 GetFamilyWakeEvent(const Resident*, u32);
bool CanResidentWakeUp(ResidentSleep*);
bool TestActiveResidentAction(ResidentMode*);
bool HasResidentActionTimerExpired(ResidentSave*);
GameTime* SetResidentSleepTransitionTime(ResidentSave*, const GameTime&);
AnimalRecord* FindAnimalRecord(AnimalData*, s32);
bool TryStartEventIfAllowed(void*, s32, s32, s32);
extern void* gEventManager;
extern void* gSaveGame;
extern GameClock* gClockAlias;

s32 UpdateResidentSleep(ResidentSleep* self, u32 events) {
    if (!self->Mode().Handle(events) && !(events & 0x800) && self->syncChild) {
        ResidentSave* child = FindSavedResident(gSaveGame, 1);
#ifdef AWL_HOST
        s32 childTask = child->taskType;
#else
        s32 childTask = child->field00[6];
#endif
        if (childTask == 1) {
            SetResidentSleepTransitionTime(
#ifdef AWL_HOST
                child, GetResidentSave(self->resident)->sleepTransition);
#else
                child, Field<GameTime>(GetResidentSave(self->resident), 0x3C));
#endif
        }
        self->syncChild = false;
    }
    return 0;
}

s32 CheckResidentWakeUp(ResidentSleep* self, u32 events) {
    if (!self->Mode().Change(events) && !(events & 0x800)) {
        if (TestActiveResidentAction(&self->Mode())) {
            ChangeResidentActivity(self->resident, 2);
        } else {
            if (!self->started) {
                if (self->action == -1) {
                    GameClock* clock = gClockAlias;
#ifdef AWL_HOST
                    if (IsGameTimeAtOrBefore(&GetResidentSave(self->resident)->sleepTransition, *clock)) {
#else
                    if (IsGameTimeAtOrBefore(&Field<GameTime>(GetResidentSave(self->resident), 0x3C),
                                             *clock)) {
#endif
                        self->action = GetFamilyWakeEvent(self->resident, events);
                        if (self->action == -1) {
                            self->started = true;
                        }
                    }
                }
                if (self->action != -1) {
                    if (events & 0x600) {
                        self->started = true;
                    } else {
                        self->started =
                            TryStartEventIfAllowed(gEventManager, self->action, 0, 0);
                    }
                }
            }
            if (self->started) {
                if (self->action == -1) {
                    if (CanResidentWakeUp(self)) {
                        ChangeResidentActivity(self->resident, 2);
                    }
                } else {
                    self->action = -1;
                }
            }
        }
    }
    return 0;
}

s32 HandleResidentTravelEvent(ResidentTravel* self, StateEvent* event) {
    if (self->state == 0 && event->kind == 0x1A) {
        self->state = 1;
        return 0;
    }
    return self->Mode().Event(event);
}

s32 HandleResidentRouteEvent(ResidentTask* self, StateEvent* event) {
    if (event->kind == 0x1A) {
        AdvanceResidentSchedule(self->resident, ChooseUnscheduledResidentLocation(self->resident));
        return 0;
    }
    return self->Mode().Event(event);
}

s32 CheckResidentTimedVisitEnd(ResidentTimedVisit* self, u32 events) {
    if (!self->Mode().Change(events) && !(events & 0x800)) {
        ResidentSave* save = GetResidentSave(self->resident);
        if (TestActiveResidentAction(&self->Mode())) {
            ChangeResidentActivity(self->resident, 3);
        } else if (HasResidentActionTimerExpired(save)) {
            self->state = 1;
        }
    }
    return 0;
}

s32 HandleResidentTimedVisitEvent(ResidentTimedVisit* self, StateEvent* event) {
    if (self->state == 0 && event->kind == 0x1A) {
        self->state = 1;
        return 0;
    }
    return self->Mode().Event(event);
}

s32 HandleResidentDetourEvent(ResidentTask* self, StateEvent* event) {
    if (event->kind == 0x1A) {
        ChangeResidentActivity(self->resident, 3);
        return 0;
    }
    return self->Mode().Event(event);
}

s32 CheckResidentTargetInteractionEnd(ResidentTask* self, u32 events) {
    if (!self->Mode().Change(events) && !(events & 0x800) && TestActiveResidentAction(&self->Mode())) {
        ChangeResidentActivity(self->resident, 3);
    }
    return 0;
}

s32 HandleResidentTargetInteractionEvent(ResidentTask* self, StateEvent* event) {
    if (event->kind == 0x1A) {
        ChangeResidentActivity(self->resident, 3);
        return 0;
    }
    return self->Mode().Event(event);
}

f32 GetMaxBirdAffectionPercent(AnimalData* animals, f32 highest) {
    for (s32 slot = 0; slot < 8; ++slot) {
        AnimalRecord* bird = FindAnimalRecord(animals, slot + 0x39);
        if (bird) {
            f32 percent = u32(bird->Affection() * 100) / 3000U;
            if (percent > highest) {
                highest = percent;
            }
        }
    }
    return highest;
}

f32 GetMaxLivestockAffectionPercent(AnimalData* animals, f32 highest) {
    for (s32 slot = 0; slot < 8; ++slot) {
        AnimalRecord* animal = FindAnimalRecord(animals, slot + 0x31);
        if (animal) {
            f32 percent = u32((animal->Affection() - 1000) * 100) / 300U;
            if (percent > highest) {
                highest = percent;
            }
        }
    }
    return highest;
}

void ActivateResidentTargetAction(ResidentTargetAction* self) {
    if (CanPlayResidentSpeechMotion(self->resident)) {
        PlayResidentStateMotion(self->resident, 5, 0);
    }
    self->active = true;
}

void DeactivateResidentTargetAction(ResidentTargetAction* self) {
    if (CanPlayResidentSpeechMotion(self->resident)) {
        PlayResidentStateMotion(self->resident, 0, 0);
    }
    self->active = false;
}

s32 TryFinishInteractiveChildPutDown(ChildPutDown* self) {
    if (self->started && IsResidentMotionFinishedOrHeld(self->resident)) {
        PlayResidentStateMotion(self->resident, 0, 0);
        SyncResidentScheduleToClock(self->resident);
        return 1;
    }
    return 0;
}

s32 TryFinishChildPutDown(ChildPutDown* self) {
    if (self->started && IsResidentMotionFinishedOrHeld(self->resident)) {
        PlayResidentStateMotion(self->resident, 0, 0);
        SyncResidentScheduleToClock(self->resident);
        return 1;
    }
    return 0;
}
}
