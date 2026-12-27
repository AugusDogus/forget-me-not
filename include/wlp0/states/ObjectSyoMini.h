#ifndef WLP0_STATES_OBJECTSYOMINI_H
#define WLP0_STATES_OBJECTSYOMINI_H

#include "game/State.h"

struct ObjectSyoMini : StateObject<0xBC> {
    s32 fn_1_BAA4();
    s32 fn_1_BAB0(StateEvent*);
    s32 PauseTombPlayer();
    s32 HoldPausedTombPlayer(StateEvent*);
    s32 BeginTombPlayerResume();
    s32 UpdateTombPlayerResume(StateEvent*);
    s32 EnterTombPlayerReady();
    s32 UpdateTombPlayerReady(StateEvent*);
    s32 BeginTombPlayerStep();
    s32 UpdateTombPlayerStep(StateEvent*);
    s32 BeginTombPlayerStepBack();
    s32 UpdateTombPlayerStepBack(StateEvent*);
};

struct MiniAction : StateObject<0x4C> {
    s32 HideTombGhost();
    s32 fn_1_CEE4(StateEvent*);
    s32 StartTombGhostFadeIn();
    s32 UpdateTombGhostFadeIn(StateEvent*);
    s32 StartTombGhostFadeOut();
    s32 UpdateTombGhostFadeOut(StateEvent*);
    s32 MarkTombGhostVisible();
    s32 fn_1_D038(StateEvent*);
    s32 HoldTombGhostForDialogue();
    s32 fn_1_D04C(StateEvent*);
};

extern StateEntry<ObjectSyoMini, 2> objectSyoMiniTable0[];
extern StateEntry<MiniAction, 2> objectSyoMiniTable1[];

#endif
