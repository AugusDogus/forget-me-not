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
