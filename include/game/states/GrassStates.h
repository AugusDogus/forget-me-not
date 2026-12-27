#ifndef GAME_STATES_GRASSSTATES_H
#define GAME_STATES_GRASSSTATES_H

#include "game/State.h"

struct GrassStates : StateObject<0x70, s8> {
    s32 ApplyDailyGrassGrowth();
    s32 HandleGrassPatchInteraction(StateEvent*);
    s32 fn_800A44F8();
    s32 FinishGrassCutting(StateEvent*);
    s32 UpdateGrassGrazing();
    s32 IgnoreGrassEventsWhileGrazed(StateEvent*);
    s32 fn_800A4588();
    s32 IgnoreGrassEventsInClearing(StateEvent*);
    s32 ResetSpringGrassVariants();
    s32 fn_800A53B8();
    s32 UpdateFallGrassVariants();
    s32 UpdateWinterGrassVariants();
};

extern StateEntry<GrassStates, 2> grassStatesTable0[];

#endif
