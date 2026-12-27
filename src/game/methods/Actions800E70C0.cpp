#include "game/ConsoleItem.h"
#include "game/ConsoleMenu.h"
#include "game/Field.h"

struct NumberCounter;
struct NumberPicker;
struct MenuArrow;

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
}

s32 DrawIconGaugeFrame(MenuDraw<IconGauge>* task) {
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
