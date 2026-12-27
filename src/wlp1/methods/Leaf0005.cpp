#include "game/Field.h"

extern "C" {

s32 DrawSeedShelf() { return 0; }

void BeginSeedShelfInput(void* self) { Field<u32>(self, 0x21E0) = 3; }

void IgnoreSeedShelfButton() {}

void IgnoreSeedShelfScroll() {}

void IgnoreSeedShelfFocus() {}

s32 DrawToolShelf() { return 0; }

void BeginToolShelfInput(void* self) { Field<u32>(self, 0x190C) = 3; }

void IgnoreToolShelfButton() {}

void IgnoreToolShelfScroll() {}

void IgnoreToolShelfFocus() {}

s32 DrawStallMenu() { return 0; }

void BeginStallMenuInput(void* self) { Field<u32>(self, 0x1B80) = 3; }

void IgnoreStallMenuButton() {}

void IgnoreStallMenuScroll() {}

void IgnoreStallMenuFocus() {}

s32 DrawAlarmMenu() { return 0; }

void FinishAlarmMenuMessage() {}

s32 DrawCalendarScreen() { return 0; }

void BeginCalendarInput(void* self) { Field<u32>(self, 0x2EAC) = 3; }

} // extern "C"
