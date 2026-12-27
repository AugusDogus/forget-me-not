#include "game/Task.h"

namespace CardConsole {
struct Menu;
}

extern "C" {
extern TaskManager* gTasksAlias;
void QueueCardTransferGauge(CardConsole::Menu*, TaskManager*);
void QueueMenuClearColor(TaskManager*, u8, u8, u8, u8);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);

void QueueSystemCardSaveMenu(CardConsole::Menu* menu) {
    TaskManager* tasks = gTasksAlias;
    QueueMenuClearColor(tasks, 0, 0, 0, 0xFF);
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    QueueCardTransferGauge(menu, tasks);
}
}
