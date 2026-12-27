#include "game/Field.h"
#include "wlp1/StorageMenu.h"

struct CookingMenu;

extern "C" {
void AddCookingIngredient(CookingMenu*);

void SelectCookingIngredient(CookingMenu* self) {
    if (Field<s32>(self, 0x5ED8) >= 1) {
        AddCookingIngredient(self);
        reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
    }
}

static inline void UpdatePanelArrows(StoragePanel& panel, u32 pages) {
    enum { LeftVisible = 0x171, RightVisible = 0x190 + LeftVisible };
    if (panel.page == 0) {
        panel.controls[LeftVisible] = 0;
    } else {
        panel.controls[LeftVisible] = 1;
    }
    if (panel.page == pages - 1) {
        panel.controls[RightVisible] = 0;
    } else {
        panel.controls[RightVisible] = 1;
    }
}

void UpdateStorageArrowVisibility(StorageMenu* self) {
    UpdatePanelArrows(self->bagPanel, self->BagPages());
    s32 boxPages = reinterpret_cast<Method0<0x10, 0x140, s32>*>(self)->Invoke();
    UpdatePanelArrows(self->boxPanel, boxPages);
}
}
