#include "dolphin/types.h"

struct NumericField;

extern "C" {
int abs(int);
u8* WriteNumericFieldDigits(NumericField*, u8*, u32);
u8* WriteMessageDecimalDigits(u32, u8*);

u8* WriteUnpaddedNumberField(NumericField* self, u8* output, s32 value) {
    u8* dst = output;
    if (value < 0) {
        dst[0] = 0x80;
        dst[1] = 0x0A;
        dst += 2;
    }
    WriteNumericFieldDigits(self, dst, abs(value));
    return output;
}

u8* WriteMessageNumber(u8* output, s32 value) {
    u8* dst = output;
    if (value < 0) {
        dst[0] = 0x80;
        dst[1] = 0x0A;
        dst += 2;
    }
    WriteMessageDecimalDigits(abs(value), dst);
    return output;
}
}
