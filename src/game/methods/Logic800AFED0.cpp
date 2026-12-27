#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
extern s32 lbl_8034705C;

s32 GetHorsePetLongDelay(Method0<0x20, 8, u8>* self, u8 first, u8 second) {
    s32 adjustment;
    if (self->Invoke()) {
        adjustment = 25;
    } else if (first) {
        adjustment = -70;
    } else if (second) {
        adjustment = -45;
    } else {
        adjustment = -10;
    }
    s32 scaled = lbl_8034705C * Field<s32>(self, 0x6C) / 100;
    adjustment = scaled + adjustment;
    return 500 - (adjustment - 10);
}

extern s32 lbl_80347060;

s32 GetHorsePetShortDelay(Method0<0x20, 8, u8>* self, u8 first, u8 second) {
    s32 adjustment;
    if (self->Invoke()) {
        adjustment = 25;
    } else if (first) {
        adjustment = -60;
    } else if (second) {
        adjustment = -35;
    } else {
        adjustment = -10;
    }
    s32 scaled = lbl_80347060 * Field<s32>(self, 0x6C) / 100;
    adjustment = scaled + adjustment;
    return 260 - (adjustment - 10);
}
}
