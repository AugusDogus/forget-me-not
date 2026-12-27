#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/CookingMenu.h"
#include "wlp1/StorageWindow.h"
#else
#include "wlp1/StorageMenu.h"
#endif

struct CookingMenu;

extern "C" {
void AddCookingIngredient(CookingMenu*);

void SelectCookingIngredient(CookingMenu* self) {
#ifdef AWL_HOST
    if (self->step >= 1) {
        AddCookingIngredient(self);
        self->UpdateItems();
    }
#else
    if (Field<s32>(self, 0x5ED8) >= 1) {
        AddCookingIngredient(self);
        reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
    }
#endif
}

static inline void UpdatePanelArrows(StoragePanel& panel, u32 pages) {
#ifdef AWL_HOST
    panel.left.visible = panel.page != 0;
    panel.right.visible = panel.page != pages - 1;
#else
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
#endif
}

void UpdateStorageArrowVisibility(StorageMenu* self) {
    UpdatePanelArrows(self->bagPanel, self->BagPages());
#ifdef AWL_HOST
    UpdatePanelArrows(self->boxPanel, self->PageCount());
#else
    s32 boxPages = reinterpret_cast<Method0<0x10, 0x140, s32>*>(self)->Invoke();
    UpdatePanelArrows(self->boxPanel, boxPages);
#endif
}
}
