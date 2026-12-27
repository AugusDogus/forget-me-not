#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"

OrderChoices::OrderMenu::~OrderMenu() {}
#else
#include "game/OrderMenu.h"

InventoryScreen::~InventoryScreen() {}
#endif
