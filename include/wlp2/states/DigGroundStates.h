#ifndef WLP2_STATES_DIGGROUNDSTATES_H
#define WLP2_STATES_DIGGROUNDSTATES_H

#include "game/State.h"

struct DigGroundStates : StateObject<0x80> {
    s32 SetUndugTileModel();
    s32 fn_3_275C(StateEvent*);
    s32 HandleDigTileEvent(StateEvent*);
    s32 SetDugTileModel();
    s32 fn_3_2800(StateEvent*);
    s32 ForwardDugTileEvent(StateEvent*);
};

extern StateEntry<DigGroundStates, 3> digGroundStatesTable[];

#endif
