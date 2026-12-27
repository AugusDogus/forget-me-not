#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
void ResetMenuAudio();
extern Agc orderGraphics;
}

OrderMenu::OrderMenu()
    : entries(buttons), entryCount(8), selected(NULL), first(&orderGraphics), second(&orderGraphics),
      moneyCounter(12, 300.0f), mode(0), state(0), page(), tools(), depth(0), confirmed(0),
      previous(0), item(0), amount(0), next(), finished(false) {
    next.scene = next.mode = 32;
    ResetMenuAudio();
    InitializeOrderMenuWidgets(this);
    SelectOrderMenuButton(this, 0);
}
} // namespace OrderChoices
#else
#include "game/OrderMenu.h"

extern "C" {
void InitializeOrderMenuWidgets(void*);
void SelectOrderMenuButton(void*, u32);
void ResetMenuAudio();
extern Agc orderGraphics;
}

InventoryScreen::InventoryScreen()
    : first(&orderGraphics), second(&orderGraphics), counter(12, 300.0f), index(0), count(0),
      page(0), x(0), y(0), width(32), height(32), selection(0) {
    offsets[0] = offsets[1] = offsets[2] = 0;
    active = 0;
    ResetMenuAudio();
    InitializeOrderMenuWidgets(this);
    SelectOrderMenuButton(this, 0);
}
#endif
