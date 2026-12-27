#include "game/Item.h"

struct DialogueItem {
    const ItemInfo* data;
};

extern "C" {
s32 DrawPagedItemMenu(u8*);
s32 DrawQuantityMenu(u8*);
u32 NextRandomWord();
extern const ItemInfo itemTableBytes[];
extern u8 lbl_802F3AAC[];
extern u8 lbl_802F3D70[];

s32 DrawEventQuantityMenu() {
    DrawQuantityMenu(lbl_802F3D70);
    return 0;
}

s32 DrawEventItemMenu() {
    DrawPagedItemMenu(lbl_802F3AAC);
    return 0;
}

DialogueItem* AssignDialogueItem(DialogueItem* self, s32 item) {
    self->data = &itemTableBytes[item];
    return self;
}

u32 RandomEventIntegerInclusive(const u32* low, const u32* high) {
    u32 minimum = *low;
    return minimum + NextRandomWord() % (*high - minimum + 1);
}
}
