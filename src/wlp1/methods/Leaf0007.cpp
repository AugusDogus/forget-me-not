#include "game/Field.h"

extern "C" {

u32 AwaitCardMenuVerification(const void* self) { return Field<u32>(self, 0x3174); }

s32 DrawTitleScreenTask() { return 0; }

s32 DrawLogoScreenTask() { return 0; }

void BeforeLogoUpdate() {}

} // extern "C"
