#include "wlp1/CardMenu.h"

static inline s32 AwaitCardDialog(CardMenuScreen* menu, u32 pressed, u32 repeat, s32 next) {
    if (PollCardMenuChanges(menu, 1 << menu->channel)) {
        MemoryCards::UnmountMemoryCard(menu->cards, menu->channel);
        return CardMenuScreen::WaitDialog;
    }
    if (!menu->HandleInput(repeat, pressed)) {
        menu->state = next;
    }
    return menu->state;
}

extern "C" s32 AwaitCardMenuFileOpen(CardMenuScreen* menu, u32 pressed, u32 repeat) {
    return AwaitCardDialog(menu, pressed, repeat, CardMenuScreen::ReadFile);
}

extern "C" s32 AwaitCardMenuSpaceDialog(CardMenuScreen* menu, u32 pressed, u32 repeat) {
    return AwaitCardDialog(menu, pressed, repeat, CardMenuScreen::PromptCreate);
}
