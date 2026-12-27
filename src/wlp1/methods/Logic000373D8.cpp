#include "wlp1/CardMenu.h"
#include "wlp1/SaveSlot.h"

extern "C" {
void BlockSystemReset();
void ForwardCardMenuDetach(s32 channel, s32 result);
void ForwardCardMenuMountResult(s32 channel, s32 result);
void UpdateCardTransferProgress(CardMenuScreen*, s32 channel, s8 active);
extern const char* lbl_2_data_44D8;

s32 UpdateCardMenuChannelSelection(CardMenuScreen* self, u32 pressed, u32 repeat) {
    PollCardMenuChanges(self, 3);
    if (!self->HandleInput(repeat, pressed) && HandleCardChannelSelection(self, repeat, pressed)) {
        if (self->cards->channels[self->channel].present) {
            self->selected = true;
            return CardMenuScreen::Mount;
        }
        if (self->cards->channels[self->channel].result == CardErrors::WrongDevice) {
            self->Show(CardMenuScreen::WrongDevice);
        } else {
            self->Show(CardMenuScreen::NoCard);
        }
    }
    return self->state;
}

s32 StartCardMenuMount(CardMenuScreen* self) {
    self->mounted = false;
    if (!MountMemoryCardAsync(self->cards, self->channel, ForwardCardMenuDetach, ForwardCardMenuMountResult)) {
        self->mountResult = self->cards->channels[self->channel].result;
        return self->MountError(self->mountResult);
    }
    return CardMenuScreen::WaitMount;
}

s32 StartCardMenuCheck(CardMenuScreen* self) {
    if (CheckMemoryCardAsync(self->cards, self->channel, NULL)) {
        return CardMenuScreen::WaitCheck;
    }
    return self->MountError(self->cards->channels[self->channel].result);
}

s32 StartCardMenuFormat(CardMenuScreen* self) {
    BlockSystemReset();
    self->Show(0x14);
    self->formatting = true;
    if (FormatMemoryCardAsync(self->cards, self->channel, NULL)) {
        return self->state;
    }
    return self->FormatError(self->cards->channels[self->channel].result);
}

s32 StartCardMenuFileCreation(CardMenuScreen* self) {
    BlockSystemReset();
    self->Show(0x17);
    self->creating = true;
    BeginCardTransferProgress(self, self->channel, 0x66000);
    if (CreateMemoryCardFileAsync(self->cards, self->channel, lbl_2_data_44D8, SaveSlot::FileSize, NULL)) {
        return self->state;
    }
    return self->CreateError(self->cards->channels[self->channel].result);
}

s32 SetCardMenuFileAttributes(CardMenuScreen* self) {
    BlockSystemReset();
    UpdateCardTransferProgress(self, self->channel, 1);
    if (SetMemoryCardFileAttributesAsync(self->cards, self->channel, 0, NULL)) {
        return CardMenuScreen::WaitAttributes;
    }
    return self->AttributeError(self->cards->channels[self->channel].result);
}
}

extern "C" s32 AwaitCardMenuFileReset(CardMenuScreen* self, u32 pressed, u32 repeat) {
    return self->UpdateDialog(pressed, repeat);
}

extern "C" s32 AwaitCardMenuEmptySlotDialog(CardMenuScreen* self, u32 pressed, u32 repeat) {
    return self->UpdateDialog(pressed, repeat);
}

extern "C" s32 AwaitCardMenuSlotOverwrite(CardMenuScreen* self, u32 pressed, u32 repeat) {
    return self->UpdateDialog(pressed, repeat);
}
