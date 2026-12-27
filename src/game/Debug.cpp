#include "game/Debug.h"

// The retail build discards these reports.
extern "C" void GameDebugReport(const char*, int, const char*, ...) {}
