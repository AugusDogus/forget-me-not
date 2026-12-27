#include "game/DisplayObject.h"
#include "game/Item.h"

struct EventModels {
    u8 data[0x538];
    GplInstance* slots[5];
};

extern "C" {
void SetItemDisplayModel(const ItemInfo**, GplInstance**);

void PlaceEventItemModel(EventModels* models, s32 index, s32 item, const Vec* position, f32 angle) {
    const ItemInfo* info = &itemTable[NoItem];
    info = &itemTable[item];
    SetItemDisplayModel(&info, &models->slots[index]);
    Mtx transform;
    PSMTXRotRad(transform, 'Y', angle);
    PSMTXTransApply(transform, transform, position->x, position->y, position->z);
    models->slots[index]->SetMatrix(transform);
}

void ResetAllEventItemModels(EventModels* models) {
    for (u32 i = 0; i < 5; ++i) {
        models->slots[i]->Initialize();
    }
}
}
