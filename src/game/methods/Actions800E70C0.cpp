#include "game/ConsoleItem.h"
#ifdef AWL_HOST
#include "game/NumberPicker.h"
typedef MenuTextBuffer MenuText;
typedef IconElement MenuArrow;
#else
#include "game/ConsoleMenu.h"
struct MenuArrow;
#endif
#include "game/Field.h"

struct NumberCounter;
struct NumberPicker;

#ifdef AWL_HOST
#include "game/IconGauge.h"
#else
struct GaugeBox {
    virtual ~GaugeBox();
    f32 x, y, width, height, depth;
    s32 color, mode;
    u8 field20[0x18];
};

struct IconGauge : ConsoleElement {
    Point position;
    f32 depth, width;
    ConsoleItem icons[20];
    GaugeBox box;
};
#endif

template <class T> struct MenuDraw : DrawTask {
    T* target;
};

struct NumberPickerRange {
    s32 current, maximum, minimum, digits;
    u8 enabled;
    bool centered, showIcon;
};

extern "C" {
void DrawConsoleItem(ConsoleItem*);
void DrawIconElement(MenuArrow*);
void DrawNumberCounterIcon(NumberCounter*);
MenuText* CopyTextBuffer(MenuText*, const MenuText*);
void UpdateAgcWindowTransition(GaugeBox*);
void DrawAgcWindowIfVisible(GaugeBox*);
extern MenuText* menuYearLabels;

s32 DrawQueuedNumberCounterIcon(MenuDraw<NumberCounter>* task) {
    DrawNumberCounterIcon(task->target);
    return 0;
}

void DrawNumberPickerIcons(NumberPicker* picker) {
#ifdef AWL_HOST
    if (picker->enabled == 1) {
        if (picker->showIcon) DrawConsoleItem(&picker->icon);
        if (picker->current != picker->maximum) DrawIconElement(&picker->up);
        if (picker->current != picker->minimum) DrawIconElement(&picker->down);
    }
#else
    const NumberPickerRange& range = Field<NumberPickerRange>(picker, 0x524);
    if (range.enabled == 1) {
        if (range.showIcon) {
            DrawConsoleItem(&Field<ConsoleItem>(picker, 8));
        }
        if (range.current != range.maximum) {
            DrawIconElement(&Field<MenuArrow>(picker, 0x15C));
        }
        if (range.current != range.minimum) {
            DrawIconElement(&Field<MenuArrow>(picker, 0x2EC));
        }
    }
#endif
}

#ifdef AWL_HOST
s32 DrawIconGaugeFrame(GaugeDraw<IconGauge>* task) {
#else
s32 DrawIconGaugeFrame(MenuDraw<IconGauge>* task) {
#endif
    IconGauge* gauge = task->target;
    UpdateAgcWindowTransition(&gauge->box);
    DrawAgcWindowIfVisible(&gauge->box);
    return 0;
}

MenuText* CopyConsoleYearLabel(MenuText* label, u16 year) {
    CopyTextBuffer(label, &menuYearLabels[year]);
    return label;
}
}
