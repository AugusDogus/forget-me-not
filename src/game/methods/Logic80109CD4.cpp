#include "game/DisplayObject.h"
#include "game/Item.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
typedef EventInterpreter EventModels;
#else
struct EventModels {
    u8 data[0x538];
    GplInstance* models[5];
};
#endif

extern "C" {
void SetItemDisplayModel(const ItemInfo**, GplInstance**);

void PlaceEventItemModel(EventModels* event, s32 index, s32 item, const Vec* position, f32 angle) {
#ifdef AWL_HOST
    if (index < 0 || index >= 5 || item < NoItem || item > LastItem) return;
#endif
    const ItemInfo* info = &itemTable[NoItem];
    info = &itemTable[item];
    SetItemDisplayModel(&info, &event->models[index]);
    Mtx transform;
    PSMTXRotRad(transform, 'Y', angle);
    PSMTXTransApply(transform, transform, position->x, position->y, position->z);
    event->models[index]->SetMatrix(transform);
}

void ResetAllEventItemModels(EventModels* event) {
    for (u32 i = 0; i < 5; ++i) {
        event->models[i]->Initialize();
    }
}
#ifdef AWL_HOST
void ResetEventItemModel(EventModels* event, s32 index) {
    if (index >= 0 && index < 5) event->models[index]->Initialize();
}
#endif
}
