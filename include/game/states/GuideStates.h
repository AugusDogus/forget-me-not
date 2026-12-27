#ifndef GAME_STATES_GUIDESTATES_H
#define GAME_STATES_GUIDESTATES_H

#include "game/State.h"

struct GuideStates : StateObject<0x104> {
    s32 fn_80085C5C();
    s32 fn_80085C68(StateEvent*);
    s32 fn_80085C74(StateEvent*);
    s32 fn_80085C60();
    s32 fn_80085C6C(StateEvent*);
    s32 UpdateFieldCameraYawTransition(StateEvent*);
    s32 fn_80085C64();
    s32 fn_80085C70(StateEvent*);
    s32 fn_80085D14(StateEvent*);
};

extern StateEntry<GuideStates, 3> guideStatesTable[];

#endif
