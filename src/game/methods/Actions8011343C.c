#include "dolphin/types.h"

void* AssignEventActorMaskBit(void* arg0, u8 arg1) {
    (*(s32*)((u8*)((void*)arg0) + 0x14)) = (s32)(arg1 != 0);
    return arg0;
}
