#include "game/ConsoleElement.h"
#include "game/Field.h"

template <s32 First, s32 Stride> static inline void SelectCardEntry(u8* menu, s32 requested) {
    s32 index = requested;
    if (index < 0) {
        index = 0;
    } else if (index >= 2) {
        index = 1;
    }

    Point position;
    u8* entry = menu + First + index * Stride;
    Field<ConsoleElement>(entry, 0).GetPosition(&position);
    Field<ConsoleElement>(menu, 0x1A4).SetPosition(&position);
    Field<s32>(menu, 0x3178) = index;
}

extern "C" {
void QueueMenuBlending(TaskManager*);
void QueueMenuDepthTests(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
extern void* gTasksAlias;

void SelectCardChannel(u8* menu, s32 channel) {
    SelectCardEntry<0x758, 0x358>(menu, channel);
}

void SelectCardSaveSlot(u8* menu, s32 slot) {
    SelectCardEntry<0xB60, 0x57C>(menu, slot);
}

void QueueTitleScreenDraw(u8* menu) {
    TaskManager* tasks = static_cast<TaskManager*>(gTasksAlias);
    QueueMenuBlending(tasks);
    QueueMenuDepthTests(tasks);
    QueueMenuAgcPass(tasks);
    Field<ConsoleElement>(menu, 0x2F4).Register(tasks);
    Field<ConsoleElement>(menu, 0x4C).Register(tasks);
    Field<ConsoleElement>(menu, 0x1A0).Register(tasks);
    Field<ConsoleElement>(menu, 0x448).Register(tasks);
    Field<ConsoleElement>(menu, 0x4E0).Register(tasks);
}
}
