#include "game/ConsoleElement.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/SystemScreens.h"
#include "wlp1/CardConsole.h"
#endif

#ifndef AWL_HOST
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

#endif

extern "C" {
void QueueMenuBlending(TaskManager*);
void QueueMenuDepthTests(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
extern void* gTasksAlias;

#ifdef AWL_HOST
void SelectCardChannel(CardConsole::Menu* menu, s32 channel) {
    menu->selection = channel < 1 ? 0 : 1;
    MenuPoint anchor;
    menu->channels[menu->selection].anchor.GetPosition(anchor);
    Point position = {anchor.x, anchor.y};
    menu->cursor.SetPosition(&position);
}

void SelectCardSaveSlot(CardConsole::Menu* menu, s32 slot) {
    menu->selection = slot < 1 ? 0 : 1;
    Point position;
    menu->slots[menu->selection].panel.GetPosition(&position);
    menu->cursor.SetPosition(&position);
}
#else
void SelectCardChannel(u8* menu, s32 channel) {
    SelectCardEntry<0x758, 0x358>(menu, channel);
}

void SelectCardSaveSlot(u8* menu, s32 slot) {
    SelectCardEntry<0xB60, 0x57C>(menu, slot);
}
#endif

#ifdef AWL_HOST
void QueueTitleScreenDraw(TitleScreen::Screen* menu) {
    TaskManager* tasks = gTasks;
#else
void QueueTitleScreenDraw(u8* menu) {
    TaskManager* tasks = static_cast<TaskManager*>(gTasksAlias);
#endif
    QueueMenuBlending(tasks);
    QueueMenuDepthTests(tasks);
    QueueMenuAgcPass(tasks);
#ifdef AWL_HOST
    menu->cursor.Register(tasks);
    menu->logo.Register(tasks);
    menu->subtitle.Register(tasks);
    menu->first.Register(tasks);
    menu->second.Register(tasks);
#else
    Field<ConsoleElement>(menu, 0x2F4).Register(tasks);
    Field<ConsoleElement>(menu, 0x4C).Register(tasks);
    Field<ConsoleElement>(menu, 0x1A0).Register(tasks);
    Field<ConsoleElement>(menu, 0x448).Register(tasks);
    Field<ConsoleElement>(menu, 0x4E0).Register(tasks);
#endif
}
}
