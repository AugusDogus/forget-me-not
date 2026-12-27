#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"
extern "C" {
void SetBoardSpriteEnabled(BoardSprite* self, u8 value) { self->enabled = value != 0; }
s32 fn_1_12438() { return 0; }
s32 fn_1_12570() { return 0; }
void BeginBoardCaptureReveal(BoardPlay* self) { self->phase = 0; }
}
#else
extern "C" {

void SetBoardSpriteEnabled(void* self, u8 value) { Field<u8>(self, 0x94) = value; }

s32 fn_1_12438() { return 0; }

s32 fn_1_12570() { return 0; }

void BeginBoardCaptureReveal(void* self) { Field<u32>(self, 0x50) = 0; }

} // extern "C"
#endif
