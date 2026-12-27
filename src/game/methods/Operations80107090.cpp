#include "game/Field.h"

struct PagedMenu;

struct ItemMenuState {
    s32* vtable;
    PagedMenu* menu;
};

extern "C" {
void* PlacementNew(u32, void*);
extern s32 lbl_802BD7C0[];
extern s32 lbl_802BD7DC[];

ItemMenuState* ConstructIdleItemMenuState(PagedMenu* menu) {
    ItemMenuState* state = static_cast<ItemMenuState*>(
        PlacementNew(sizeof(ItemMenuState), &Field<u8>(menu, 0x5C)));
    if (state != NULL) {
        state->vtable = lbl_802BD7DC;
        state->menu = menu;
        state->vtable = lbl_802BD7C0;
    }
    return state;
}
}
