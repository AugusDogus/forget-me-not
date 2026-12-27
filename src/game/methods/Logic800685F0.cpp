#include "game/Field.h"

struct ActionArgs {
    s32 type;
    u8 payload[0x14];
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 TryFinishResidentSequenceTurn(void* self) {
    if (0.0f == Field<f32>(self, 0x28)) {
        ActionArgs args;
        args.type = 0;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0xC, resident + 0x1B8, resident, &args);
        return 1;
    }
    return 0;
}
}
