#include "game/Field.h"
#include "game/RucksackNavigation.h"

extern "C" {

void DefaultConsoleBeginFrame() {}

void DefaultConsoleEndFrame() {}

s32 DefaultConsoleSceneLeave() { return 0; }

void IgnoreDigsiteMessageRequest() {}

void IgnoreDigsiteMessageClear() {}

void IgnoreRucksackScroll(void*, s32, RucksackButton*) {}

void SkipDigsiteFocusUpdate() {}

void IgnoreDigsiteTabSelection() {}

void IgnoreDigsiteTabScroll() {}

void IgnoreDigsiteItemSelection() {}

void IgnoreDigsiteHeldItemSelection() {}

s32 GetDigsiteMenuPageCount() { return 1; }

void IgnoreRucksackPageClose() {}

s32 SkipConsoleTaskLateUpdate() { return 0; }

s32 SkipConsoleTaskEndUpdate() { return 0; }

s32 SkipConsoleTaskTick() { return 0; }

void SkipSeedInFocusUpdate() {}

void IgnoreSeedInTabSelection() {}

void IgnoreSeedInTabScroll() {}

s32 SkipConsoleTaskDraw() { return 0; }

} // extern "C"
