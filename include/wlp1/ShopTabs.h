#ifndef WLP1_SHOP_TABS_H
#define WLP1_SHOP_TABS_H

#include "game/FrameSelection.h"
#include "wlp1/ShopMenu.h"

extern const AgcKeys<32> frameKeys_Wlp1_11DC;
extern "C" {
extern Agc registerGraphics;
void BuildRegisterRecords(ShopMenu*, s32 year, s32 season, s32 day);
}

namespace Register {
inline Point Position(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[index];
    const AgcFrameData* frame = registerGraphics.Frame(key.root, key.group, key.frame);
    Point point = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return point;
}

inline void Place(ConsoleElement& widget, u32 index) {
    const Point point = Position(index);
    widget.SetPosition(&point);
    widget.SetDepth(900.0f);
}

inline void RefreshTab(ShopMenu* menu, Category category) {
    menu->category = category;
    menu->selector.Set(category);
    menu->page = 0;
    BuildRegisterRecords(menu, menu->year, menu->season, menu->day);
    RefreshRegisterPage(menu);
}
} // namespace Register

#endif
