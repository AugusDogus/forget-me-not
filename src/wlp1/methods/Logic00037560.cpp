#include "game/Virtual.h"
#include "wlp1/SaveSlot.h"
#ifdef AWL_HOST
#include "sdk/modules.h"
#include "wlp1/CardConsole.h"
#endif

// Resolve the lower slots before CodeWarrior instantiates the full menu interface.
typedef char CheckMenuPrefixSize[sizeof(VirtualSlots<0x10, 0xA0>) == 0x10 + sizeof(void*) ? 1 : -1];

namespace CardActions {
#ifdef AWL_HOST
typedef CardConsole::Menu Menu;
typedef CardChannelWidget ChannelView;
typedef CardSlotWidget SlotView;
#else
struct Dialog : VirtualSlots<0, 0xC> {
    virtual void Show(s32 message, s32 channel, s32 slot) = 0;
    virtual void Close() = 0;
    virtual void Dispatch() = 0;
    virtual u8 HandleInput(s32 buttons, s32 pressed) = 0;
};

struct ChannelView {
    u8 data[0x358];
};

struct SlotView {
    u8 data[0x57C];
};

struct Menu : VirtualSlots<0x10, 0x118> {
    virtual s32 MountError(s32 result) = 0;
    virtual s32 FormatError(s32 result) = 0;
    virtual s32 OpenError(s32 result) = 0;
    virtual s32 CreateError(s32 result) = 0;
    virtual s32 WriteError(s32 result) = 0;
    virtual s32 AttributeError(s32 result) = 0;
    virtual s32 StatusError(s32 result) = 0;
    virtual s32 ReadError(s32 result) = 0;
    virtual s32 SaveError(s32 result) = 0;

    u8 prefix[0x4C - 0x14];
    Dialog* dialog;
    u8 data[0x418 - 0x50];
    u8 title[0x98];
    ChannelView channels[2];
    SlotView slots[2];
    u8 rest[0x3160 - 0x1658];
    MemoryCards::Manager* cards;
    SaveDataManager* file;
    u8 reserved[8];
    s32 mode;
    s32 state;
    s32 selection;
    s32 channel;
    s32 slot;
    u16 changes;
    u16 changedChannels;
    u8 padding[0x31B0 - 0x3188];
    s32 mountResult;
    u8 selected;
    u8 mounted;
    u8 formatting;
    u8 creating;
    u8 skipStatus;

    bool Detached();
};
#endif

extern "C" {
void BlockSystemReset();
void UnblockSystemReset();
void SetMenuLabelText(void*, const void*);
void CenterConsoleLabel(void*);
const void* GetMessageText(void*, s32, s32);
u8 PollCardMenuChanges(Menu*, u16);
void UpdateCardTransferProgress(Menu*, s32, s8);
void SetCardChannelPresence(Menu*, ChannelView*, u8);
s32 SelectCardSaveSlot(Menu*, s32);
void PopulateCardSaveSlot(Menu*, SlotView*, s32);
extern const char* lbl_2_data_44D8;
extern void* gMessageBank;
extern s32* gRuntimeState;
}

#ifdef AWL_HOST
} // namespace CardActions

inline bool CardConsole::Menu::Detached() {
    return CardActions::PollCardMenuChanges(this, 1 << channel) != 0;
}

namespace CardActions {
#else
inline bool Menu::Detached() {
    return PollCardMenuChanges(this, 1 << channel) != 0;
}
#endif

extern "C" {
s32 PollCardMenuMount(Menu* self) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    if (self->mounted) {
        switch (self->mountResult) {
        case 0:
        case -6:
            return 7;
        default:
            return self->MountError(self->mountResult);
        }
    }
    return self->state;
}

s32 PollCardMenuCheck(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        self->dialog->Close();
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            return 0xB;
        } else {
            return self->MountError(result);
        }
    }
    return self->state;
}

s32 PollCardMenuFormat(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    if (self->formatting && PollMemoryCardOperation(self->cards, self->channel)) {
        self->dialog->Close();
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            return 5;
        } else {
            return self->FormatError(result);
        }
    }
    return self->state;
}

s32 OpenCardMenuFile(Menu* self) {
    if (!OpenMemoryCardFile(self->cards, self->channel, lbl_2_data_44D8)) {
        return self->OpenError(self->cards->channels[self->channel].result);
    }
    if (!HasMemoryCardFileBanner(self->cards, self->channel)) {
        self->dialog->Show(0x2B, self->channel, 0);
        return 0x2F;
    }
    return 0xC;
}

s32 CheckCardMenuFreeSpace(Menu* self) {
    if (!QueryMemoryCardFreeSpace(self->cards, self->channel)) {
        return self->MountError(self->cards->channels[self->channel].result);
    }
    if (IsMemoryCardSpaceInsufficient(self->cards, self->channel, SaveSlot::FileSize)) {
        if (IsMemoryCardFileLimitExceeded(self->cards, self->channel, 1)) {
            switch (self->mode) {
            case 0:
            case 1:
                self->dialog->Show(0x10, self->channel, 0);
                break;
            case 2:
                self->dialog->Show(0x20, self->channel, 1);
                break;
            }
        } else {
            switch (self->mode) {
            case 0:
            case 1:
                self->dialog->Show(0xD, self->channel, 0x2F);
                break;
            case 2:
                self->dialog->Show(0x1F, self->channel, 0x2F);
                break;
            }
        }
    } else if (IsMemoryCardFileLimitExceeded(self->cards, self->channel, 1)) {
        switch (self->mode) {
        case 0:
        case 1:
            self->dialog->Show(0xE, self->channel, 1);
            break;
        case 2:
            self->dialog->Show(0x20, self->channel, 1);
            break;
        }
    }
    return 0xE;
}

s32 PollCardMenuFileCreation(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    if (self->creating) {
        UpdateCardTransferProgress(self, self->channel, 1);
        if (PollMemoryCardOperation(self->cards, self->channel)) {
            s32 result = self->cards->channels[self->channel].result;
            if (!result) {
                MarkCreatedCardFileOpen(self->cards, self->channel);
                return 0x11;
            }
            return self->CreateError(result);
        }
    }
    return self->state;
}

s32 PollCardMenuFileAttributes(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    UpdateCardTransferProgress(self, self->channel, 1);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            return 0x13;
        } else {
            return self->AttributeError(result);
        }
    }
    return self->state;
}

s32 WriteCardMenuFile(Menu* self) {
    BlockSystemReset();
    UpdateCardTransferProgress(self, self->channel, 1);
    self->cards->channels[self->channel].writeOffset = 0;
    if (WriteMemoryCardFileAsync(self->cards, self->channel, self->file->buffer, SaveSlot::FileSize, NULL)) {
        return 0x14;
    }
    return self->WriteError(self->cards->channels[self->channel].result);
}

s32 PollCardMenuFileWrite(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    UpdateCardTransferProgress(self, self->channel, 1);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            if (self->skipStatus) {
                self->skipStatus = 0;
                return 0x17;
            }
            return 0x15;
        } else {
            return self->WriteError(result);
        }
    }
    return self->state;
}

s32 SetCardMenuFileStatus(Menu* self) {
    BlockSystemReset();
    UpdateCardTransferProgress(self, self->channel, 1);
    if (SetMemoryCardFileStatusAsync(self->cards, self->channel, self->file->cardStatus, NULL)) {
        return 0x16;
    }
    return self->StatusError(self->cards->channels[self->channel].result);
}

s32 PollCardMenuFileStatus(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    UpdateCardTransferProgress(self, self->channel, 1);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        self->dialog->Close();
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            return 0x17;
        } else {
            return self->StatusError(result);
        }
    }
    return self->state;
}

s32 ReadCardMenuFile(Menu* self) {
    self->cards->channels[self->channel].readOffset = 0;
    if (ReadMemoryCardFileAsync(self->cards, self->channel, self->file->buffer, SaveSlot::FileSize, NULL)) {
        return 0x18;
    }
    return self->ReadError(self->cards->channels[self->channel].result);
}

s32 PollCardMenuFileRead(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            return 0x19;
        } else {
            return self->ReadError(result);
        }
    }
    return self->state;
}

s32 VerifyCardMenuFile(Menu* self) {
    s32 state = self->state;
    if (VerifySaveFileChecksum(self->file)) {
        self->dialog->Close();
        switch (self->mode) {
        case 0:
        case 1:
            ReadSaveFileHeader(self->file);
            state = 0x1D;
            break;
        case 2:
            state = 0x2E;
            break;
        }
    } else {
        self->dialog->Close();
        self->dialog->Show(0x2B, 0, 0);
        state = 0x2F;
    }
    return state;
}

s32 PromptCardMenuFileReset(Menu* self) {
    UnblockSystemReset();
    BeforeCardFileResetPrompt(self->file);
    self->dialog->Show(0x2B, self->channel, 0);
    return 0x1C;
}

s32 ShowCardMenuSaveSlots(Menu* self) {
    UnblockSystemReset();
    void* messages = gMessageBank;
    switch (self->mode) {
    case 1:
        SetMenuLabelText(&self->title, GetMessageText(messages, 0x41, 0x11E));
        CenterConsoleLabel(&self->title);
        break;
    case 0:
        if (AreSaveSlotsEmpty(self->file)) {
            self->dialog->Show(0x11, self->channel, 0);
            UnmountMemoryCard(self->cards, self->channel);
            return 0x2F;
        }
        SetMenuLabelText(&self->title, GetMessageText(messages, 0x41, 0x11F));
        CenterConsoleLabel(&self->title);
        break;
    }
    for (s32 i = 0; i < 2; ++i) {
        PopulateCardSaveSlot(self, &self->slots[i], i);
    }
#ifdef AWL_HOST
    self->slot = AwlCardSlot();
#else
    self->slot = gRuntimeState[0x398 / 4];
#endif
    SelectCardSaveSlot(self, self->slot);
    return 0x1E;
}

s32 WriteCardMenuSaveHeader(Menu* self) {
    BlockSystemReset();
    UpdateCardTransferProgress(self, self->channel, 1);
    self->cards->channels[self->channel].writeOffset = GetSaveHeaderWriteOffset(self->file);
    if (WriteMemoryCardFileAsync(self->cards, self->channel, GetSaveHeaderWriteBuffer(self->file),
                                 SaveSlot::BlockSize, NULL)) {
        return 0x28;
    }
    return self->SaveError(self->cards->channels[self->channel].result);
}

static inline s32 PollSave(Menu* self, s32 pressed, s32 buttons, s32 next) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    UpdateCardTransferProgress(self, self->channel, 1);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            return next;
        } else {
            return self->SaveError(result);
        }
    }
    return self->state;
}

s32 PollCardMenuSaveHeaderWrite(Menu* self, s32 pressed, s32 buttons) {
    return PollSave(self, pressed, buttons, 0x29);
}

s32 WriteCardMenuSaveSlot(Menu* self) {
    BlockSystemReset();
    UpdateCardTransferProgress(self, self->channel, 1);
    self->cards->channels[self->channel].writeOffset = GetSaveSlotWriteOffset(self->file, self->slot);
    if (WriteMemoryCardFileAsync(self->cards, self->channel, GetSaveSlotWriteBuffer(self->file, self->slot),
                                 SaveSlot::TransferSize(self->file), NULL)) {
        return 0x2A;
    }
    return self->SaveError(self->cards->channels[self->channel].result);
}

s32 PollCardMenuSaveSlotWrite(Menu* self, s32 pressed, s32 buttons) {
    return PollSave(self, pressed, buttons, 0x2B);
}

s32 WriteCardMenuChecksumAndArtwork(Menu* self) {
    BlockSystemReset();
    UpdateCardTransferProgress(self, self->channel, 1);
    self->cards->channels[self->channel].writeOffset = 0;
    if (WriteMemoryCardFileAsync(self->cards, self->channel, self->file->buffer, SaveSlot::BlockSize, NULL)) {
        return 0x2C;
    }
    return self->SaveError(self->cards->channels[self->channel].result);
}

s32 PollCardMenuChecksumAndArtworkWrite(Menu* self, s32 pressed, s32 buttons) {
    if (self->Detached()) {
        UnmountMemoryCard(self->cards, self->channel);
        return 0x2F;
    }
    self->dialog->HandleInput(buttons, pressed);
    UpdateCardTransferProgress(self, self->channel, 1);
    if (PollMemoryCardOperation(self->cards, self->channel)) {
        s32 result = self->cards->channels[self->channel].result;
        if (result == 0) {
            self->dialog->Close();
            self->dialog->Show(5, self->channel, self->slot + 1);
            return 0x2F;
        } else {
            return self->SaveError(result);
        }
    }
    return self->state;
}

u8 PollCardMenuChanges(Menu* self, u16 channelMask) {
    u8 changed = 0;
    s32 i;
    if (DetectMemoryCardChanges(self->cards, &self->changes, &self->changedChannels)) {
        for (i = 0; i < 2; ++i) {
            if (self->cards->channels[i].present) {
                SetCardChannelPresence(self, &self->channels[i], 1);
            } else {
                SetCardChannelPresence(self, &self->channels[i], 0);
            }
        }
        if (channelMask) {
            if (self->changes & 1) {
                for (i = 0; i < 2; ++i) {
                    if ((1 << i) & (channelMask & self->changedChannels)) {
                        self->dialog->Close();
                        self->dialog->Show(1, i, 0);
                        changed = 1;
                    }
                }
            }
            if (self->changes & 2) {
                for (i = 0; i < 2; ++i) {
                    if ((1 << i) & (channelMask & self->changedChannels)) {
                        self->dialog->Close();
                        self->dialog->Show(2, i, 0);
                        changed = 1;
                    }
                }
            }
        }
    }
    return changed;
}
}
} // namespace CardActions
