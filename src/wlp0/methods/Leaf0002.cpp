#include "game/Field.h"

extern "C" {

void SetBoardSpriteEnabled(void* self, u8 value) { Field<u8>(self, 0x94) = value; }

s32 fn_1_12438() { return 0; }

s32 fn_1_12570() { return 0; }

void BeginBoardCaptureReveal(void* self) { Field<u32>(self, 0x50) = 0; }

} // extern "C"
