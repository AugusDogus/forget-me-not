#include "game/Field.h"
#include "game/Item.h"
#ifdef AWL_HOST
#include "wlp1/NameEntry.h"
#include "wlp1/ShopMenu.h"
#endif

struct NameEntry;
struct ShopMenu;

enum MenuPhase {
    BeginFadeIn,
    FadingIn,
    BeginInput,
    ReadingInput,
    BeginFadeOut,
    FadingOut,
    Finished
};

extern "C" {
void UpdateNameEntryAnimations(NameEntry*);
void StartNameEntryFadeIn(NameEntry*);
s32 PollNameEntryFadeIn(NameEntry*);
void BeginNameEntryInput(NameEntry*);
s32 UpdateNameEntryInput(NameEntry*);
void StartNameEntryFadeOut(NameEntry*);
#ifdef AWL_HOST
s32 PollNameEntryFadeOut(NameEntry*);
#else
u8 PollNameEntryFadeOut(NameEntry*);
#endif
void QueueNameEntryDraw(NameEntry*);
void StartShopMenuFadeIn(ShopMenu*);
s32 PollShopMenuFadeIn(ShopMenu*);
void BeginShopMenuInput(ShopMenu*);
s32 UpdateRegisterMenuInput(ShopMenu*);
void StartShopMenuFadeOut(ShopMenu*);
u8 PollShopMenuFadeOut(ShopMenu*);
void UpdateShopMenuAnimations(ShopMenu*);
void QueueShopMenuDraw(ShopMenu*);
extern const u8 itemTableBytes[];

s32 CanStoreInRefrigerator(const void*, s32 item) {
    return (Field<ItemInfo>(itemTableBytes, item * sizeof(ItemInfo)).group >> 1) & 1;
}

s32 CanStoreInFoodStock(const void*, s32 item) {
    return (Field<ItemInfo>(itemTableBytes, item * sizeof(ItemInfo)).group >> 1) & 1;
}

s32 DairyPageAcceptsItem(const void*, s32 item) {
    return (Field<ItemInfo>(itemTableBytes, item * sizeof(ItemInfo)).group >> 4) & 1;
}

s32 UpdateNameEntryMenu(NameEntry* self) {
    bool draw = true;
    UpdateNameEntryAnimations(self);
#ifdef AWL_HOST
    switch (static_cast<u32>(self->state)) {
#else
    switch (Field<u32>(self, 0x1150)) {
#endif
    case BeginFadeIn:
        StartNameEntryFadeIn(self);
        draw = false;
        /* fallthrough */
    case FadingIn:
        PollNameEntryFadeIn(self);
        break;
    case BeginInput:
        BeginNameEntryInput(self);
        /* fallthrough */
    case ReadingInput:
        UpdateNameEntryInput(self);
        break;
    case BeginFadeOut:
        StartNameEntryFadeOut(self);
        /* fallthrough */
    case FadingOut:
        if (PollNameEntryFadeOut(self) != 0) {
            draw = false;
        }
        break;
    case Finished:
    default:
        draw = false;
        break;
    }
    if (draw) {
        QueueNameEntryDraw(self);
    }
    return 0;
}

s32 UpdateShopMenu(ShopMenu* self) {
    bool draw = true;
    UpdateShopMenuAnimations(self);
#ifdef AWL_HOST
    switch (self->state) {
#else
    switch (Field<u32>(self, 0x7984)) {
#endif
    case BeginFadeIn:
        StartShopMenuFadeIn(self);
        draw = false;
        /* fallthrough */
    case FadingIn:
        PollShopMenuFadeIn(self);
        break;
    case BeginInput:
        BeginShopMenuInput(self);
        /* fallthrough */
    case ReadingInput:
        UpdateRegisterMenuInput(self);
        break;
    case BeginFadeOut:
        StartShopMenuFadeOut(self);
        /* fallthrough */
    case FadingOut:
        if (PollShopMenuFadeOut(self) != 0) {
            draw = false;
        }
        break;
    case Finished:
    default:
        draw = false;
        break;
    }
    if (draw) {
        QueueShopMenuDraw(self);
    }
    return 0;
}
}
