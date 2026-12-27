#include "game/Task.h"

TaskManager* gTasks;

TaskManager::TaskManager() : Singleton<TaskManager, &gTasks>(this) {}

TaskManager::~TaskManager() {}
