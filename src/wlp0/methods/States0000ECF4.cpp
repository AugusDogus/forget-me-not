#include "game/Field.h"
#include "game/State.h"
#include "wlp0/states/ObjectSyoDrink.h"

#ifdef AWL_HOST
#include "wlp0/MiniCostume.h"
extern "C" s32 EnterDrinkPlayerState(DrinkPlayer* self, s32 nextState) {
    s32& previousState = self->previous;
#else
extern "C" s32 EnterDrinkPlayerState(ObjectSyoDrink* self, s32 nextState) {
    s32& previousState = Field<s32>(self, 0xC4);
#endif
    previousState = self->state;
    self->state = nextState;
    return (self->*objectSyoDrinkTable0[self->state].enter)();
}
