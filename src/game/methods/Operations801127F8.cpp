#include "game/Item.h"

#ifdef AWL_HOST
#include "game/DialogueProfile.h"

extern "C" {
const ItemInfo** ConstructDialogueItem(const ItemInfo**, s32);
DialogueItem* AssignDialogueItem(DialogueItem*, s32);
s32 GetDialogueItemPrice(const ItemInfo**);
bool HasDialogueItemFlag(const ItemInfo**, s32);
}

DialogueItem::DialogueItem(s32 item) { ConstructDialogueItem(&data, item); }

DialogueItem& DialogueItem::operator=(s32 item) {
    return *AssignDialogueItem(this, item);
}

u32 DialogueItem::Price() const {
    const ItemInfo* item = data;
    return GetDialogueItemPrice(&item);
}

bool DialogueItem::HasFlag(s32 flag) const {
    const ItemInfo* item = data;
    return HasDialogueItemFlag(&item, flag);
}

s32 DialogueItem::Category() const { return data->category; }
u8 DialogueItem::Trait0() const { return data->field12[0]; }
u8 DialogueItem::Trait1() const { return data->field12[1]; }
u8 DialogueItem::Trait2() const { return data->field12[2]; }
#else
struct DialogueItem {
    const ItemInfo* data;
};
#endif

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
