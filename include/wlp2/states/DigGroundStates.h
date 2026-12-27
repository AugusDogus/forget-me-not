#ifndef WLP2_STATES_DIGGROUNDSTATES_H
#define WLP2_STATES_DIGGROUNDSTATES_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldActor.h"

struct RoomPiece;

struct DigGroundStates : LinkedActor {
    DigGroundStates() : LinkedActor(-1, 11, 0x36), object(NULL), state(0), index(0), active(0) {}

    RoomPiece* object;
    s32 state;
    s32 index;
    u8 active;
#else
struct DigGroundStates : StateObject<0x80> {
#endif
    s32 SetUndugTileModel();
    s32 fn_3_275C(StateEvent*);
    s32 HandleDigTileEvent(StateEvent*);
    s32 SetDugTileModel();
    s32 fn_3_2800(StateEvent*);
    s32 ForwardDugTileEvent(StateEvent*);
};

extern StateEntry<DigGroundStates, 3> digGroundStatesTable[];

#endif
