#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/ScreenEffect.h"
#include "wlp1/ShopMenu.h"

extern "C" {
extern const GXColor opaqueBlack, transparentBlack;
extern ConversationWindow* gDialogTask;

void StartShopMenuFadeIn(ShopMenu* self) {
    gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
    self->state = 1;
}

s32 PollShopMenuFadeIn(ShopMenu* self) {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    self->state = 2;
    return 1;
}

void StartShopMenuFadeOut(ShopMenu* self) {
    gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
    self->state = 5;
}

u8 PollShopMenuFadeOut(ShopMenu* self) {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    self->finished = true;
    self->state = 6;
    return 1;
}

void DrawRegisterOverallPicture(ShopMenu* self, TaskManager* tasks) {
    if (self->category == Register::Overall) {
        self->picture.Register(tasks);
    }
}

void SetRegisterCellFocus(ShopMenu*, ConsoleElement* widget, bool focused) {
    widget->SetState(focused ? 2 : 3);
}

void ShowRegisterButtonHelp(ShopMenu* self) {
    if (self->current->help != 0) {
        gDialogTask->dialog.kind = 2;
        self->Queue(self->current->help | 0x20000000, 0, 0);
    }
}
#else
extern "C" {
void StartScreenFadeBetweenColors(s32, void*, void*, s32, s32, f32);
u8 IsScreenFading(s32);
extern s32 lbl_2_rodata_1260;
extern s32 lbl_2_rodata_1264;
extern s32 lbl_2_rodata_126C;
extern s32 lbl_2_rodata_1270;
extern s32 gScreenEffectsAlias;
extern void* gDialogTask;

void StartShopMenuFadeIn(void* self) {
    s32 localC;
    s32 local8;

    local8 = lbl_2_rodata_1264;
    localC = lbl_2_rodata_1260;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &localC, &local8, 0, 0, 0.25f);
    Field<s32>(self, 0x7984) = 1;
}

s32 PollShopMenuFadeIn(void* self) {
    if (IsScreenFading(gScreenEffectsAlias) == 0) {
        Field<s32>(self, 0x7984) = 2;
        return 1;
    }
    return 0;
}

void StartShopMenuFadeOut(void* self) {
    s32 localC;
    s32 local8;

    local8 = lbl_2_rodata_1270;
    localC = lbl_2_rodata_126C;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &localC, &local8, 1, 0, 0.25f);
    Field<s32>(self, 0x7984) = 5;
}

s32 PollShopMenuFadeOut(void* self) {
    if (IsScreenFading(gScreenEffectsAlias) == 0) {
        Field<s8>(self, 0x79C8) = 1;
        Field<s32>(self, 0x7984) = 6;
        return 1;
    }
    return 0;
}

u8* DrawRegisterOverallPicture(u8* self) {
    s32 value;
    u8* value2;
    u8* value3;

    value3 = self;
    value = Field<s32>(value3, 0x7994);
    if (value != 2) {
        if (value < 2) {
            return value3;
        }
        return value3;
    }
    value2 = value3 + 0x2438;
    value3 = (u8*)reinterpret_cast<Method0<0x4, 0x18, u8*>*>(value2)->Invoke();
    return value3;
}

s32 SetRegisterCellFocus(s32 arg0, void* arg1, u8 arg2) {
    if (arg2 != 0) {
        return reinterpret_cast<Method1<0x4, 0x14, s32, s32>*>(arg1)->Invoke(2);
    }
    return reinterpret_cast<Method1<0x4, 0x14, s32, s32>*>(arg1)->Invoke(3);
}

void* ShowRegisterButtonHelp(void* self) {
    void* value;
    void** value2;

    value = Field<void*>(self, 0x9C0);
    if (Field<u16>((void*)value, 0x34) != 0) {
        Field<s32>(gDialogTask, 0x58) = 2;
        value2 = Field<void**>(self, 0x4C);
        value = reinterpret_cast<Method3<0x0, 0xc, void*, s32, s32, s32>*>(value2)->Invoke(
            Field<u16>(Field<void*>(self, 0x9C0), 0x34) | 0x20000000, 0, 0);
    }
    return value;
}
#endif

#ifdef AWL_HOST
}
#include "wlp1/OrderPrices.h"

namespace OrderChoices {
void InventorySlot::SetDepth(f32 z) {
    price.SetDepth(z);
    depth = z;
    background.SetDepth(z);
    overlay.SetDepth(z);
    caption.SetDepth(z);
}

bool InventorySlot::Register(TaskManager* tasks) {
    if (occupied) price.Register(tasks);
    background.Register(tasks);
    bool result = overlay.Register(tasks);
    return occupied ? caption.Register(tasks) : result;
}

void ItemPriceSlot::SetDepth(f32 z) {
    picture.SetDepth(z);
    badge.SetDepth(z);
    InventorySlot::SetDepth(z);
}

bool ItemPriceSlot::Register(TaskManager* tasks) {
    if (occupied) {
        picture.Register(tasks);
        badge.Register(tasks);
    }
    return InventorySlot::Register(tasks);
}

void TextPriceSlot::SetDepth(f32 z) {
    picture.SetDepth(z);
    name.SetDepth(z);
    InventorySlot::SetDepth(z);
}

bool TextPriceSlot::Register(TaskManager* tasks) {
    if (occupied) {
        picture.Register(tasks);
        name.Register(tasks);
    }
    return InventorySlot::Register(tasks);
}

void ModelPriceSlot::SetDepth(f32 z) {
    model.SetDepth(z);
    name.SetDepth(z);
    InventorySlot::SetDepth(z);
}

bool ModelPriceSlot::Register(TaskManager* tasks) {
    if (occupied) {
        model.Register(tasks);
        name.Register(tasks);
    }
    return InventorySlot::Register(tasks);
}
} // namespace OrderChoices
#else
s32 SetInventorySlotDepth(u8* self, f32 farg0) {
    Field<f32>(self, 0x34C) = farg0;
    reinterpret_cast<Method0<0x4, 0x10, s32>*>(self + 4)->Invoke();
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x158)->Invoke(farg0);
    return reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x2AC)->Invoke(farg0);
}

s32 RegisterInventorySlotWidgets(u8* self, s32 arg1) {
    s32 value;

    reinterpret_cast<Method0<0x4, 0x18, s32>*>(self + 4)->Invoke();
    value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x158)->Invoke(arg1);
    if (Field<u8>(self, 0x354) != 0) {
        value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2AC)->Invoke(arg1);
    }
    return value;
}

s32 SetItemPriceSlotDepth(u8* self, f32 farg0) {
    reinterpret_cast<Method0<0x4, 0x10, s32>*>(self + 0x360)->Invoke();
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x4B4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x608)->Invoke(farg0);
    Field<f32>(self, 0x34C) = farg0;
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x158)->Invoke(farg0);
    return reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x2AC)->Invoke(farg0);
}

s32 RegisterItemPriceSlotWidgets(u8* self, s32 arg1) {
    s32 value;

    if (Field<u8>(self, 0x354) != 0) {
        reinterpret_cast<Method0<0x4, 0x18, s32>*>(self + 0x360)->Invoke();
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x4B4)->Invoke(arg1);
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x608)->Invoke(arg1);
    }
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 4)->Invoke(arg1);
    value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x158)->Invoke(arg1);
    if (Field<u8>(self, 0x354) != 0) {
        value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2AC)->Invoke(arg1);
    }
    return value;
}

s32 SetNamedPriceSlotDepth(u8* self, f32 farg0) {
    reinterpret_cast<Method0<0x4, 0x10, s32>*>(self + 0x360)->Invoke();
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x4B4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x54C)->Invoke(farg0);
    Field<f32>(self, 0x34C) = farg0;
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x158)->Invoke(farg0);
    return reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x2AC)->Invoke(farg0);
}

s32 RegisterNamedPriceSlotWidgets(u8* self, s32 arg1) {
    s32 value;

    if (Field<u8>(self, 0x354) != 0) {
        reinterpret_cast<Method0<0x4, 0x18, s32>*>(self + 0x360)->Invoke();
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x4B4)->Invoke(arg1);
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x54C)->Invoke(arg1);
    }
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 4)->Invoke(arg1);
    value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x158)->Invoke(arg1);
    if (Field<u8>(self, 0x354) != 0) {
        value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2AC)->Invoke(arg1);
    }
    return value;
}

s32 SetModelPriceSlotDepth(u8* self, f32 farg0) {
    reinterpret_cast<Method0<0x4, 0x10, s32>*>(self + 0x364)->Invoke();
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x5B4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x64C)->Invoke(farg0);
    Field<f32>(self, 0x34C) = farg0;
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x158)->Invoke(farg0);
    return reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x2AC)->Invoke(farg0);
}

s32 RegisterModelPriceSlotWidgets(u8* self, s32 arg1) {
    s32 value;

    if (Field<u8>(self, 0x354) != 0) {
        reinterpret_cast<Method0<0x4, 0x18, s32>*>(self + 0x364)->Invoke();
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x5B4)->Invoke(arg1);
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x64C)->Invoke(arg1);
    }
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 4)->Invoke(arg1);
    value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x158)->Invoke(arg1);
    if (Field<u8>(self, 0x354) != 0) {
        value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2AC)->Invoke(arg1);
    }
    return value;
}

s32 SetProductPriceSlotDepth(u8* self, f32 farg0) {
    reinterpret_cast<Method0<0x4, 0x10, s32>*>(self + 0x360)->Invoke();
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x4B4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x54C)->Invoke(farg0);
    Field<f32>(self, 0x34C) = farg0;
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x158)->Invoke(farg0);
    return reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x2AC)->Invoke(farg0);
}

s32 RegisterProductPriceSlotWidgets(u8* self, s32 arg1) {
    s32 value;

    if (Field<u8>(self, 0x354) != 0) {
        reinterpret_cast<Method0<0x4, 0x18, s32>*>(self + 0x360)->Invoke();
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x4B4)->Invoke(arg1);
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x54C)->Invoke(arg1);
    }
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 4)->Invoke(arg1);
    value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x158)->Invoke(arg1);
    if (Field<u8>(self, 0x354) != 0) {
        value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2AC)->Invoke(arg1);
    }
    return value;
}

s32 SetAlternatePriceSlotDepth(u8* self, f32 farg0) {
    reinterpret_cast<Method0<0x4, 0x10, s32>*>(self + 0x360)->Invoke();
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x4B4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x54C)->Invoke(farg0);
    Field<f32>(self, 0x34C) = farg0;
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 4)->Invoke(farg0);
    reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x158)->Invoke(farg0);
    return reinterpret_cast<Method1<0x4, 0x10, s32, f32>*>(self + 0x2AC)->Invoke(farg0);
}

s32 SetAlternatePriceSlotVisible(u8* self, s32 arg1) {
    s32 value;

    if (Field<u8>(self, 0x354) != 0) {
        reinterpret_cast<Method0<0x4, 0x18, s32>*>(self + 0x360)->Invoke();
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x4B4)->Invoke(arg1);
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x54C)->Invoke(arg1);
    }
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 4)->Invoke(arg1);
    value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x158)->Invoke(arg1);
    if (Field<u8>(self, 0x354) != 0) {
        value = reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2AC)->Invoke(arg1);
    }
    return value;
}
}
#endif
