#include "game/Field.h"
#include "game/GameTime.h"

struct Cow;
struct LargeAnimal;

extern "C" {
u8 IsGameTimeUnset(const GameTime*);
void SetLargeAnimalState(LargeAnimal*, s32);
void DispatchLargeAnimalCommand(LargeAnimal*, s32);
u8 TryPlanPriorityCowMovement(LargeAnimal*);
s32 ChooseIdleCowActivity(Cow*);

u8 IsCowLactationTimerUnset(const Cow* cow) {
    return IsGameTimeUnset(&Field<GameTime>(cow, 0x124)) != 0;
}

void TickCowIdle(LargeAnimal* self) {
    if (TryPlanPriorityCowMovement(self) != 0) {
        SetLargeAnimalState(self, 4);
        return;
    }
    DispatchLargeAnimalCommand(self, ChooseIdleCowActivity(Field<Cow*>(self, 0xD0)));
}
}
