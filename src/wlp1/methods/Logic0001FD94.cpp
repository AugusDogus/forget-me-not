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
