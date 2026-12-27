#ifndef GAME_STATES_STATES801048C4_H
#define GAME_STATES_STATES801048C4_H

#include "game/State.h"

#ifdef AWL_HOST
#include "game/Task.h"
struct States801048C4 : StateObject<sizeof(TaskLinks)> {
#else
struct States801048C4 : StateObject<0x48> {
#endif
    s32 fn_801023D4();
    s32 fn_801023D8();
    s32 BeginDialogueWindowOpening();
    s32 DrawInitialDialoguePanel();
    s32 UpdateDialogueWindowOpening();
    s32 DrawOpeningDialoguePanel();
    s32 UpdateDialogueWindowPlayback();
    s32 DrawActiveDialogueWindow();
    s32 UpdateDialogueWindowClosing();
    s32 DrawClosingDialoguePanel();
};

struct Commands801048C4 {
    s32 UpdateMessageReveal();
    s32 UpdateMessageLineScroll();
    s32 WaitForMessageAdvance();
    s32 UpdateMessageChoice();
    s32 HoldPausedMessagePlayback();
    s32 CanCloseFinishedDialogue();
};

extern StateEntry<States801048C4, 2, s32 (States801048C4::*)(), s32 (States801048C4::*)()> states801048C4Table0[];

#endif
