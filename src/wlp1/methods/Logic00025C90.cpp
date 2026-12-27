#include "wlp1/OrderScreen.h"

struct OrderFormat {
    OrderFormat();

    virtual ~OrderFormat() {}

    u32 Size(const u8* format);
    u8* Write(u8* dest, const u8* format);

    const u8* names[8];
    s32 counts[8];
    s32 messages[8];
    s32 field64;
};

namespace OrderChoices {
extern "C" {
void ShowAnimalOrderCategories(OrderMenu* self, OrderStep* frame) {
    void* messages = gMessageBank;
    frame->count = 4;
    self->labels[0].Assign(GetMessageText(messages, 0x41, 0x41));
    self->labels[1].Assign(GetMessageText(messages, 0x41, 0x43));
    self->labels[2].Assign(GetMessageText(messages, 0x41, 0x42));
    self->labels[3].Assign(GetMessageText(messages, 0x41, 0x45));
    self->ShowList(frame->count, NULL);
    self->choices.showMarker = true;
    self->page = orderPages[frame->kind];
}

void ShowCattlePurchaseOptions(OrderMenu* self, OrderStep* frame) {
    void* messages = gMessageBank;
    frame->count = 8;
    const u8* format = GetMessageText(messages, 0x41, 0x1D);
    for (int i = 0; i < frame->count; ++i) {
        OrderFormat args;
        GetOrderAnimalDisplayName(&self->labels[i], lbl_2_rodata_12CC[i]);
        args.counts[0] = GetAnimalPurchasePrice(lbl_2_rodata_12CC[i]);
        self->prices[i].Reserve(args.Size(format));
        args.Write(self->prices[i].Data(), format);
    }
    self->ShowList(frame->count, self->prices);
    self->choices.showMarker = true;
    self->page = orderPages[frame->kind];
}
}
} // namespace OrderChoices
