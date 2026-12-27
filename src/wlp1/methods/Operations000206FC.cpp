#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
void StartOrderMenuFadeIn(OrderMenu*);
s32 PollOrderMenuFadeIn(OrderMenu*);
void ActivateOrderMenuInput(OrderMenu*);
s32 UpdateOrderMenuInput(OrderMenu*);
void StartOrderMenuFadeOut(OrderMenu*);
s32 FinishOrderMenuExit(OrderMenu*);
void UpdateOrderMenuCursor(OrderMenu*);
}

s32 OrderMenu::BeginUpdate(u32) {
    OrderMenu* self = this;
#else
extern "C" {
s32 StartOrderMenuFadeIn(void*);
s32 PollOrderMenuFadeIn(void*);
s32 ActivateOrderMenuInput(void*);
s32 UpdateOrderMenuInput(void*);
s32 StartOrderMenuFadeOut(void*);
u8 FinishOrderMenuExit(void*);
void RegisterOrderMenuWidgets(void*);
void UpdateOrderMenuCursor(void*);

s32 UpdateOrderMenu(void* self) {
#endif
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateOrderMenuCursor(self);
#ifdef AWL_HOST
    value = self->mode;
#else
    value = Field<u32>(self, 0x459C);
#endif
    switch (value) {
    case 0:
        StartOrderMenuFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollOrderMenuFadeIn(self);
        break;
    case 2:
        ActivateOrderMenuInput(self);
        /* fallthrough */
    case 3:
        UpdateOrderMenuInput(self);
        break;
    case 4:
        StartOrderMenuFadeOut(self);
        /* fallthrough */
    case 5:
        if (FinishOrderMenuExit(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        RegisterOrderMenuWidgets(self);
    }
    return 0;
}
}
