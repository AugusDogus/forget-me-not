#ifndef WLP0_STATES_OBJECTSYODRINK_H
#define WLP0_STATES_OBJECTSYODRINK_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"

struct ObjectSyoDrink : PositionedActor, Task {
    explicit ObjectSyoDrink(s32 id) : PositionedActor(id, 1, 0), state(0) {}
    s32 state;
#else
struct ObjectSyoDrink : StateObject<0xBC> {
#endif
    s32 StartDrinkPlayerIdle();
    s32 UpdateDrinkPlayerIdle(StateEvent*);
    s32 PauseDrinkPlayer();
    s32 fn_1_EE5C(StateEvent*);
    s32 ResumeDrinkPlayer();
    s32 fn_1_EE7C(StateEvent*);
    s32 StartDrinkPlayerTilt();
    s32 UpdateDrinkPlayerTilt(StateEvent*);
    s32 StartDrinkPlayerHold();
    s32 UpdateDrinkPlayerHold(StateEvent*);
    s32 StartDrinkPlayerReturnToIdle();
    s32 UpdateDrinkPlayerReturnToIdle(StateEvent*);
    s32 StartDrinkPlayerFinalTilt();
    s32 UpdateDrinkPlayerFinalTilt(StateEvent*);
    s32 StartDrinkPlayerReturnToHold();
    s32 UpdateDrinkPlayerReturnToHold(StateEvent*);
    s32 StartDrinkGuideStandingMotion();
    s32 UpdateDrinkGuideStandingMotion(StateEvent*);
    s32 StartDrinkGuideWalk();
    s32 UpdateDrinkGuideWalk(StateEvent*);
};

extern StateEntry<ObjectSyoDrink, 2> objectSyoDrinkTable0[];
extern StateEntry<ObjectSyoDrink, 2> objectSyoDrinkTable1[];

#endif
