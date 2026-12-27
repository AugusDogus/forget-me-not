#include "game/Item.h"

struct ActionState;
extern "C" const ItemInfo itemTableBytes[];

extern "C" s32 GetPlayerBasicMotionColumn(ActionState*, s32 item, s32 target) {
    s32 category = itemTableBytes[item].category;
    if (u32(category - 1) <= 1 || category == 4 || item == 0x4FF) {
        return 3;
    }
    if (item != NoItem) {
        return 1;
    }
    if (target != 0) {
        return 2;
    }
    return 0;
}
