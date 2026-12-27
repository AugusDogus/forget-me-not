#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#include "game/FrameEvents.h"
#include "game/LivestockRecord.h"

extern "C" {
void PlayCowActionMotion(AnimalModel*, s32, s32, u8);
void DispatchLargeAnimalCommand(LargeAnimal*, s32);
s32 TryPlanPriorityCowMovement(LargeAnimal*);
void HandFeedLivestock(Livestock*, s32);
void FinishCowNightRest(Livestock*);
u8 IsCowNearCalving(Livestock*);
s32 ChooseIdleCowActivity(Livestock*);
s32 ChooseAlternateIdleCowActivity(Livestock*);
bool IsWaypointPathFinished(AnimalRoute*);
u8 IsCurrentMotionFinished(const void*);

void FinishBirdPickup(SmallAnimal* self) {
    if (IsCurrentMotionFinished(&self->model->playback)) {
        SetBirdState(self, self->previous == 2 ? 8 : self->previous == 3 ? 9 : 7);
    }
}

void FinishBirdPlacement(SmallAnimal* self) {
    if (IsCurrentMotionFinished(&self->model->playback)) {
        SetBirdState(self, self->previous == 9 ? 3 : self->previous == 8 ? 2 : 5);
    }
}

u8 IsCowMilkingWindowOpen(Livestock* self) {
    if (!IsGameTimeUnset(&self->calving) && self->calving.Days(NULL) >= 42) {
        return 0;
    }
    return !IsCowNearCalving(self) && !self->milked && self->nextMilking <= *gClock;
}

void TickAlternateCowIdle(LargeAnimal* self) {
    if (TryPlanPriorityCowMovement(self)) {
        SetLargeAnimalState(self, 4);
    } else {
        DispatchLargeAnimalCommand(self, ChooseAlternateIdleCowActivity(self->data));
    }
}

void CheckCowWakeTime(LargeAnimal* self) {
    if (self->data->wakeTime <= *gClock) {
        FinishCowNightRest(self->data);
        if (self->data->Sick()) {
            DispatchLargeAnimalCommand(self, ChooseIdleCowActivity(self->data));
        } else {
            SetLargeAnimalState(self, 1);
        }
    }
}

static inline void FinishCowReaction(LargeAnimal* self, s32 next) {
    if (IsCurrentMotionFinished(&self->model->playback)) {
        SetLargeAnimalState(self, next);
    }
}

void FinishCowMissingFeedReaction(LargeAnimal* self) { FinishCowReaction(self, 0); }
void FinishCowArrivalReaction(LargeAnimal* self) { FinishCowReaction(self, 0); }
void FinishCowTalkReaction(LargeAnimal* self) { FinishCowReaction(self, self->previous); }
void FinishCowPettingReaction(LargeAnimal* self) { FinishCowReaction(self, self->previous); }
void FinishCowWashReaction(LargeAnimal* self) { FinishCowReaction(self, self->previous); }
void FinishCowBrushReaction(LargeAnimal* self) { FinishCowReaction(self, self->previous); }
void FinishCowAnnoyanceReaction(LargeAnimal* self) { FinishCowReaction(self, self->previous); }

void CheckCowMilkingQueueArrival(LargeAnimal* self) {
    if (IsWaypointPathFinished(&self->route)) {
        gSaveGame->queue.Arrive(self->data->id);
        SetLargeAnimalState(self, 14);
    }
}

void EnterCowMilkingQueueIdle(LargeAnimal* self) {
    PlayCowActionMotion(self->model, self->data->kind, 0, self->data->Sick());
}

void PlayCowMilkingMotion(LargeAnimal* self) {
    EnterCowMilkingQueueIdle(self);
}

void BeginCowHandFeeding(CowController* self) {
    PlayCowActionMotion(self->display, self->animal->kind, 4, self->animal->Sick());
    HandFeedLivestock(self->animal, self->item);
}
}
#else
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void MarkLivestockQueueArrival(s32, s32);
u8 IsGameTimeAfter(void*, s32);
u8 IsGameTimeUnset(void*);
void PlayCowActionMotion(s32, s32, s32, s32);
s32 SetBirdState(void*, s32);
void SetLargeAnimalState(void*, s32);
void DispatchLargeAnimalCommand(void*, s32);
u8 TryPlanPriorityCowMovement(void*);
void HandFeedLivestock(void*, s32);
void FinishCowNightRest(void*);
u8 IsCowNearCalving(void*);
s32 ChooseIdleCowActivity(void*);
s32 ChooseAlternateIdleCowActivity(s32);
u8 IsWaypointPathFinished(void*);
u8 IsCurrentMotionFinished(s32);
extern s32 gSaveGame;
extern s32 gClockAlias;

void FinishBirdPickup(void* self) {
    s32 value;

    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        value = Field<s32>(self, 0x148);
        switch (value) {
        case 2:
            SetBirdState(self, 8);
            return;
        case 3:
            SetBirdState(self, 9);
            return;
        default:
            SetBirdState(self, 7);
            break;
        }
    }
}

void FinishBirdPlacement(void* self) {
    s32 value;

    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        value = Field<s32>(self, 0x148);
        switch (value) {
        case 9:
            SetBirdState(self, 3);
            return;
        case 8:
            SetBirdState(self, 2);
            return;
        default:
            SetBirdState(self, 5);
            break;
        }
    }
}

s32 IsCowMilkingWindowOpen(u8* self) {
    if ((IsGameTimeUnset(self + 0x124) == 0) &&
        (reinterpret_cast<Method1<0x4, 0xc, u32, s32>*>(self + 0x124)->Invoke(0) >= 0x2AU)) {
        return 0;
    }
    if (IsCowNearCalving(self) != 0) {
        return 0;
    }
    if ((Field<u8>(self, 0x175) != 0) || (IsGameTimeAfter(self + 0xB8, gClockAlias) != 0)) {
        return 0;
    }
    return 1;
}

void TickAlternateCowIdle(void* self) {
    if (TryPlanPriorityCowMovement(self) != 0) {
        SetLargeAnimalState(self, 4);
        return;
    }
    DispatchLargeAnimalCommand(self, ChooseAlternateIdleCowActivity(Field<s32>(self, 0xD0)));
}

void CheckCowWakeTime(u8* self) {
    u8* value;

    if (IsGameTimeAfter(Field<u8*>(self, 0xD0) + 0x13C, gClockAlias) == 0) {
        FinishCowNightRest(Field<u8*>(self, 0xD0));
        value = Field<u8*>(self, 0xD0);
        if (reinterpret_cast<Method0<0x20, 0x8, u8>*>(value)->Invoke() != 0) {
            DispatchLargeAnimalCommand(self, ChooseIdleCowActivity(Field<u8*>(self, 0xD0)));
            return;
        }
        SetLargeAnimalState(self, 1);
    }
}

void FinishCowMissingFeedReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, 0);
    }
}

void FinishCowArrivalReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, 0);
    }
}

void CheckCowMilkingQueueArrival(u8* self) {
    if (IsWaypointPathFinished(self + 0x174) != 0) {
        MarkLivestockQueueArrival(gSaveGame + 0x118F4, Field<s32>(Field<u8*>(self, 0xD0), 8));
        SetLargeAnimalState(self, 0xE);
    }
}

void EnterCowMilkingQueueIdle(void* self) {
    s32 value;
    void* value2;

    value2 = Field<void*>(self, 0xD0);
    value = Field<s32>(value2, 0);
    PlayCowActionMotion(Field<s32>(self, 0xD8), value, 0,
                reinterpret_cast<Method0<0x20, 0x8, s32>*>(value2)->Invoke());
}

void FinishCowTalkReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, Field<s32>(self, 0x114));
    }
}

void FinishCowPettingReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, Field<s32>(self, 0x114));
    }
}

void FinishCowWashReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, Field<s32>(self, 0x114));
    }
}

void FinishCowBrushReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, Field<s32>(self, 0x114));
    }
}

void PlayCowMilkingMotion(void* self) {
    s32 value;
    void* value2;

    value2 = Field<void*>(self, 0xD0);
    value = Field<s32>(value2, 0);
    PlayCowActionMotion(Field<s32>(self, 0xD8), value, 0,
                reinterpret_cast<Method0<0x20, 0x8, s32>*>(value2)->Invoke());
}

void BeginCowHandFeeding(void* self) {
    s32 value;
    void* value2;

    value2 = Field<void*>(self, 0xD0);
    value = Field<s32>(value2, 0);
    PlayCowActionMotion(Field<s32>(self, 0xD8), value, 4,
                reinterpret_cast<Method0<0x20, 0x8, s32>*>(value2)->Invoke());
    HandFeedLivestock(Field<void*>(self, 0xD0), Field<s32>(self, 0x120));
}

void FinishCowAnnoyanceReaction(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xD8) + 0x54) != 0) {
        SetLargeAnimalState(self, Field<s32>(self, 0x114));
    }
}
}
#endif
