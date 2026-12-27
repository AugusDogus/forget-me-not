#ifdef AWL_HOST
#include "game/ConsoleIcon.h"
#include "game/ConsoleItem.h"

// Clang devirtualizes calls on embedded members of the recovered menu views.
// Dispatch through the interface installed by each real widget constructor.
extern "C" {
void AwlDestroyConsoleItem(ConsoleItem* item, s16 deleting) {
    if (deleting > 0) {
        delete item;
    } else if (item) {
        item->ConsoleItem::~ConsoleItem();
    }
}

void SetWidgetPosition(ConsoleElement* element, const Point* point) {
    element->SetPosition(point);
}

void GetWidgetPosition(ConsoleElement* element, Point* point) {
    element->GetPosition(point);
}

void SetWidgetDepth(ConsoleElement* element, f32 depth) {
    element->SetDepth(depth);
}

void QueueWidget(ConsoleElement* element, TaskManager* tasks) {
    element->Register(tasks);
}

void SetWidgetTarget(ConsoleItem* item, const Point* point) {
    item->SetTarget(point);
}

void SelectWidgetIcon(ConsoleIcon* icon, s32 index) {
    icon->Select(index);
}
}
#endif
