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
