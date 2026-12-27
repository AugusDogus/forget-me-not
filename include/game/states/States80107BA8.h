#ifndef GAME_STATES_STATES80107BA8_H
#define GAME_STATES_STATES80107BA8_H

#include "game/State.h"

struct States80107BA8 {
    s32 SkipIdleChoiceMenuUpdate();
    s32 SkipIdleChoiceMenuDraw();
    s32 UpdateChoiceMenuOpening();
    s32 DrawOpeningChoiceMenu();
    s32 HandleChoiceMenuInput();
    s32 DrawActiveChoiceMenu();
    s32 UpdateChoiceMenuClosing();
    s32 DrawClosingChoiceMenu();
};

#endif
