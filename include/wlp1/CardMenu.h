#ifndef WLP1_CARD_MENU_H
#define WLP1_CARD_MENU_H

#include "game/ConsoleElement.h"
#include "game/ConsoleMenu.h"
#include "game/ConsoleMovie.h"
#include "game/MemoryCards.h"
#include "game/MenuAnchor.h"

struct SaveDataManager;
struct SoundManager;

namespace CardErrors {
enum Result {
    Busy = -1,
    WrongDevice = -2,
    NoCard = -3,
    NoFile = -4,
    IOError = -5,
    Broken = -6,
    Exists = -7,
    NoEntry = -8,
    InsufficientSpace = -9,
    NoPermission = -10,
    Limit = -11,
    NameTooLong = -12,
    Encoding = -13,
    Canceled = -14,
    Fatal = -128
};
} // namespace CardErrors

#ifdef AWL_HOST
#include "wlp1/CardConsole.h"

Task* CreateCardSaveMenu(const char* file, s32 line);

struct CardMenuScreen : CardConsole::Menu {
#else
struct IconGauge : ConsoleElement {
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    u8 data[0x1B08 - sizeof(ConsoleElement)];
};

struct CardChannelWidget {
    IconPicture icon, highlight;
    MenuAnchor anchor;
    IconLabel name;
    bool present;
};

struct CardSlotWidget {
    IconPicture panel;
    IconLabel player, chapter, farm, year, season, day, time;
};

// The three card menu vtables share these task and selection handlers.
template <int Slot> struct CardMenuSlots : CardMenuSlots<Slot - 4> {
    virtual void Reserved(ReservedSlot<Slot>*);
};

template <> struct CardMenuSlots<0x50> : Task {
    s32 Draw(u32);
};

template <> struct CardMenuSlots<0x54> : CardMenuSlots<0x50> {
    virtual void Queue();
};

// The mode constructors use the exported MenuController and reserved slot names.
// Both interfaces place the dialog pointer at 0x4C and the first picture at 0x50.
template <int LastSlot, class Dialog> struct CardMenuLayout : CardMenuSlots<LastSlot>, virtual Dialog {
#endif
    enum Mode { Load, Save, SystemSave };
    enum State {
        ProbeChannels = 2,
        SelectChannel = 4,
        Mount = 5,
        WaitMount = 6,
        WaitCheck = 8,
        PromptFormat = 9,
        WaitFormat = 10,
        CheckSpace = 13,
        PromptCreate = 15,
        WaitCreate = 16,
        WaitAttributes = 18,
        ReadFile = 23,
        CheckLoadSlot = 31,
        WaitEmptySlot = 32,
        LoadSlot = 33,
        PromptOverwrite = 35,
        WaitOverwrite = 36,
        PrepareSlotWrite = 37,
        AdvanceSlotWrite = 38,
        WaitDialog = 47
    };
    enum Message {
        Detached = 1,
        NoCard = 9,
        WrongDevice = 10,
        Format = 0x19,
        CreateFile = 0x29
    };

#ifdef AWL_HOST
    using CardConsole::Menu::Queue;
    void Queue(s32 kind, s32 index, s32 number) { dialog->Show(kind, index, number); }
    s32 UpdateDialog(u32 pressed, u32 repeat) { return CardConsole::Menu::WaitDialog(pressed, repeat); }
#else
    IconPicture background;
    MenuLabelBase cursor;
    IconLabel title;
    CardChannelWidget channels[2];
    CardSlotWidget slots[2];
    IconGauge gauge;
    MemoryCards::Manager* cards;
    SaveDataManager* file;
    SoundManager* sound;
    s32 phase;
    s32 mode;
    s32 state;
    s32 selection;
    s32 channel;
    s32 slot;
    u16 changes;
    u16 changedChannels;
    ConsoleMovie::Transition transition;
    bool finished;
    s32 transferred;
    s32 total;
    bool active;
    s32 mountResult;
    bool selected;
    bool mounted;
    bool formatting;
    bool creating;
    bool skipStatus;
};

struct CardMenuScreen : CardMenuLayout<0x10C, MenuDialog> {
    using MenuDialog::Queue;
    virtual s32 UpdateDialog(u32 pressed, u32 repeat);
    virtual s32 Shutdown();
    virtual s32 MountError(s32 result);
    virtual s32 FormatError(s32 result);
    virtual s32 OpenError(s32 result);
    virtual s32 CreateError(s32 result);
    virtual s32 WriteError(s32 result);
    virtual s32 AttributeError(s32 result);
#endif

    void Show(s32 message, s32 slotNumber = 0) {
        Queue(message, channel, slotNumber);
    }
};

extern "C" {
u8 PollCardMenuChanges(CardMenuScreen*, u16 channelMask);
s32 BeginCardTransferProgress(CardMenuScreen*, s32 channel, s32 size);
void SelectCardChannel(CardMenuScreen*, s32 channel);
u8 HandleCardChannelSelection(CardMenuScreen*, u32 repeat, u32 pressed);
}

#endif
