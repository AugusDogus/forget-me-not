#include "wlp1/CardMenu.h"

extern "C" {
u8 HandleCardFileSelection(CardMenuScreen*, u32 repeat, u32 pressed);

s32 UpdateCardMenuSlotSelection(CardMenuScreen* menu, u32 pressed, u32 repeat) {
    if (PollCardMenuChanges(menu, 1 << menu->channel)) {
        MemoryCards::UnmountMemoryCard(menu->cards, menu->channel);
        return CardMenuScreen::WaitDialog;
    }
    if (!menu->HandleInput(repeat, pressed) && HandleCardFileSelection(menu, repeat, pressed)) {
        menu->Close();
        switch (menu->mode) {
        case CardMenuScreen::Load:
            menu->state = CardMenuScreen::CheckLoadSlot;
            break;
        case CardMenuScreen::Save:
            menu->state = CardMenuScreen::PromptOverwrite;
            break;
        }
    }
    return menu->state;
}
}
