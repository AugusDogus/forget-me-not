#include "wlp2/states/DigGroundStates.h"

typedef DigGroundStates Owner;

StateEntry<DigGroundStates, 3> digGroundStatesTable[] = {
    {&Owner::SetUndugTileModel, {&Owner::fn_3_275C, &Owner::HandleDigTileEvent}},
    {&Owner::SetDugTileModel, {&Owner::fn_3_2800, &Owner::ForwardDugTileEvent}},
};
