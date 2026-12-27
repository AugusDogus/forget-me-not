#include "game/Field.h"
#include "game/GameTime.h"

#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#include "game/LivestockRecord.h"
typedef Livestock Cow;
#else
struct Cow;
struct LargeAnimal;
#endif

extern "C" {
u8 IsGameTimeUnset(const GameTime*);
void SetLargeAnimalState(LargeAnimal*, s32);
void DispatchLargeAnimalCommand(LargeAnimal*, s32);
u8 TryPlanPriorityCowMovement(LargeAnimal*);
s32 ChooseIdleCowActivity(Cow*);

u8 IsCowLactationTimerUnset(const Cow* cow) {
#ifdef AWL_HOST
    return IsGameTimeUnset(&cow->calving) != 0;
#else
    return IsGameTimeUnset(&Field<GameTime>(cow, 0x124)) != 0;
#endif
}

void TickCowIdle(LargeAnimal* self) {
    if (TryPlanPriorityCowMovement(self) != 0) {
        SetLargeAnimalState(self, 4);
        return;
    }
#ifdef AWL_HOST
    DispatchLargeAnimalCommand(self, ChooseIdleCowActivity(self->data));
#else
    DispatchLargeAnimalCommand(self, ChooseIdleCowActivity(Field<Cow*>(self, 0xD0)));
#endif
}
}
