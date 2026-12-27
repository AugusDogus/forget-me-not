#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/ToolShelf.h"
#include "wlp1/StallMenu.h"
#endif

extern "C" {

s32 DrawSeedShelf() { return 0; }

#ifdef AWL_HOST
void BeginSeedShelfInput(SeedShelf* self) { self->state = 3; }
#else
void BeginSeedShelfInput(void* self) { Field<u32>(self, 0x21E0) = 3; }
#endif

void IgnoreSeedShelfButton() {}

void IgnoreSeedShelfScroll() {}

void IgnoreSeedShelfFocus() {}

s32 DrawToolShelf() { return 0; }

#ifdef AWL_HOST
void BeginToolShelfInput(ToolShelf* self) { self->state = 3; }
#else
void BeginToolShelfInput(void* self) { Field<u32>(self, 0x190C) = 3; }
#endif

void IgnoreToolShelfButton() {}

void IgnoreToolShelfScroll() {}

void IgnoreToolShelfFocus() {}

s32 DrawStallMenu() { return 0; }

#ifdef AWL_HOST
void BeginStallMenuInput(BarnMenu* self) { self->mode = 3; }
#else
void BeginStallMenuInput(void* self) { Field<u32>(self, 0x1B80) = 3; }
#endif

void IgnoreStallMenuButton() {}

void IgnoreStallMenuScroll() {}

void IgnoreStallMenuFocus() {}

s32 DrawAlarmMenu() { return 0; }

void FinishAlarmMenuMessage() {}

s32 DrawCalendarScreen() { return 0; }

void BeginCalendarInput(void* self) { Field<u32>(self, 0x2EAC) = 3; }

} // extern "C"
