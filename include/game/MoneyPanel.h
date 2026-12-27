#ifndef GAME_MONEY_PANEL_H
#define GAME_MONEY_PANEL_H

#include "game/ChoiceMenu.h"

struct MoneyPanel : StandardMenuPanel {
    MoneyPanel();
    virtual ~MoneyPanel();
    u8 text[0x2C];
};

#endif
