#include "dolphin/types.h"

extern "C" {
extern s32 lbl_803158C8[];

s32 GetAsciiKeyFlag(u8 key) {
    if (key < '0' || key > 'z') {
        return 0;
    }
    return lbl_803158C8[key - '0'];
}
}
