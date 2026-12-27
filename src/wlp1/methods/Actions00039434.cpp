#include "game/ConsoleItem.h"
#include "game/Field.h"
#include "game/MemoryCards.h"

#ifdef AWL_HOST
#include "wlp1/CardConsole.h"
#endif
#ifndef AWL_HOST
struct CardTransferProgress {
    s32 startBytes;
    s32 totalBytes;
    s8 active;
};

struct CardMenuChannel {
    ConsoleItem icon;
    ConsoleItem highlight;
    u8 anchor[0x14];
    u8 name[0x98];
    bool present;
};

#endif

extern "C" {
s32 GetMemoryCardTransferredBytes(MemoryCards::Manager*, s32 channel);
void ConstructConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void ConstructMenuLabel(void*, const void*);
void SetIconGaugeCount(void*, s32);
extern s32 lbl_2_data_33DC;
extern s32 lbl_2_data_3410;

#ifdef AWL_HOST
void UpdateCardTransferProgress(CardConsole::Menu* menu, s32 channel, s8 active) {
    menu->active = active != 0;
    s32 bytes = GetMemoryCardTransferredBytes(menu->cards, channel) - menu->transferred;
    SetIconGaugeCount(&menu->gauge, bytes / (menu->total / 20));
}
#else
void UpdateCardTransferProgress(u8* menu, s32 channel, s8 active) {
    CardTransferProgress& progress = Field<CardTransferProgress>(menu, 0x31A4);
    progress.active = active;
    MemoryCards::Manager* cards = Field<MemoryCards::Manager*>(menu, 0x3160);
    s32 bytes = GetMemoryCardTransferredBytes(cards, channel) - progress.startBytes;
    SetIconGaugeCount(menu + 0x1658, bytes / (progress.totalBytes / 20));
}

CardMenuChannel* ConstructCardMenuChannel(CardMenuChannel* channel) {
    ConstructConsoleItem(&channel->icon, NULL, 0, 0, 0, NULL);
    ConstructConsoleItem(&channel->highlight, NULL, 0, 0, 0, NULL);
    Field<s32*>(channel->anchor, 4) = &lbl_2_data_33DC;
    Field<s32*>(channel->anchor, 4) = &lbl_2_data_3410;
    ConstructMenuLabel(channel->name, NULL);
    return channel;
}
#endif
}

namespace MemoryCards {
Manager::~Manager() {
    for (s32 channel = 0; channel < 2; ++channel) {
        UnmountMemoryCard(this, channel);
    }
}
} // namespace MemoryCards
