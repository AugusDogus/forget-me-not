#ifdef AWL_HOST
#include "wlp1/OrderPrices.h"

extern "C" {
extern const f32 orderSlotDepth, modelPitch, modelYaw, orderSlotRoll;
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
void SetMoneyCounterColors(MoneyCounter*, u32, u32);
void SetMoneyCounterDigits(MoneyCounter*, s32);
}

namespace OrderChoices {
InventorySlot::InventorySlot(s32 empty, s32 kind)
    : background(NULL), overlay(NULL), caption(0), origin(), depth(900.0f), style(kind),
      occupied(false), id(empty), value(0), price(12, orderSlotDepth), emptyId(empty) {
    caption.SetText(GetMessageText(gMessageBank, 0x41, 0x36));
    caption.SetColors(labelBlack, labelWhite);
    SetMoneyCounterColors(&price, labelWhite, labelBlack);
    SetMoneyCounterDigits(&price, 5);
    price.visible = false;
}

ItemPriceSlot::ItemPriceSlot()
    : InventorySlot(OrderList::NoKind), picture(NULL), badge(NULL) {}

TextPriceSlot::TextPriceSlot(s32 empty, s32 kind)
    : InventorySlot(empty, kind), picture(NULL), name(1) {
    name.SetColors(labelWhite, labelBlack);
}

NamedPriceSlot::NamedPriceSlot() : TextPriceSlot(OrderList::NoKind), hasName(false) {}

ModelPriceSlot::ModelPriceSlot() : InventorySlot(0), quantity(0), name(1) {
    name.SetColors(labelWhite, labelBlack);
    SetMenuIconRotation(&model, modelPitch, modelYaw, orderSlotRoll);
    model.showBackground = false;
}
} // namespace OrderChoices
#else
#include "game/OrderSlots.h"

ItemPriceSlot::ItemPriceSlot() : id(31), value(0), price(12, orderSlotDepth) {
    style = 0;
    InitPrice(price);
}

NamedPriceSlot::NamedPriceSlot()
    : id(31), value(0), name(1), price(12, orderSlotDepth), hasName(0) {
    style = 0;
    SetMenuLabelColors(&name, labelWhite, labelBlack);
    InitPrice(price);
}

extern "C" {
extern const f32 lbl_2_rodata_12B8;
extern const f32 lbl_2_rodata_12BC;
extern const f32 lbl_2_rodata_1290;
}

ModelPriceSlot::ModelPriceSlot()
    : id(0), value(0), quantity(0), model(500.0f), name(1), price(12, orderSlotDepth) {
    style = 0;
    SetMenuLabelColors(&name, labelWhite, labelBlack);
    InitPrice(price);
    model.SetRotation(lbl_2_rodata_12B8, lbl_2_rodata_12BC, lbl_2_rodata_1290);
    model.visible = 0;
}
#endif
