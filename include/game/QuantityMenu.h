#ifndef GAME_QUANTITY_MENU_H
#define GAME_QUANTITY_MENU_H

#include "game/ChoiceMenu.h"

#include "game/QuantityState.h"

struct QuantityMenu {
    QuantityMenu();
    virtual ~QuantityMenu();
    u8 cancel;
    s32 maximum, minimum, value;
    StandardMenuPanel panel;
#ifdef AWL_HOST
    u8 state[sizeof(QuantityState) + 2 * sizeof(MenuMarker) + 8] __attribute__((aligned(__alignof__(QuantityState))));
#else
    u8 state[0x14C];
#endif

    QuantityState* State() {
        return reinterpret_cast<QuantityState*>(state);
    }
};

#endif
