#include "wlp1/CardMenu.h"

namespace CardErrors {
static inline void ShowError(CardMenuScreen* self, s32 standard, s32 alternate) {
    switch (self->mode) {
    case CardMenuScreen::Load:
    case CardMenuScreen::Save:
        self->Show(standard);
        break;
    case CardMenuScreen::SystemSave:
        self->Show(alternate);
        break;
    }
}

static inline void FailWrite(CardMenuScreen* self) {
    self->Close();
    ShowError(self, 0xB, 0x1E);
    CloseMemoryCardFile(self->cards, self->channel);
}

static inline void FailFile(CardMenuScreen* self, s32 message) {
    self->Close();
    self->Show(message);
    CloseMemoryCardFile(self->cards, self->channel);
}

extern "C" {
s32 HandleCardMenuMountError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case Fatal:
        ShowError(self, 0xF, 0x2C);
        state = CardMenuScreen::WaitDialog;
        break;
    case IOError:
        ShowError(self, 0xF, 0x2C);
        state = CardMenuScreen::WaitDialog;
        break;
    case NoCard:
        self->Show(CardMenuScreen::NoCard);
        state = CardMenuScreen::WaitDialog;
        break;
    case WrongDevice:
        self->Show(CardMenuScreen::WrongDevice);
        state = CardMenuScreen::WaitDialog;
        break;
    case Busy:
        unmount = false;
        break;
    case Encoding:
        self->Show(CardMenuScreen::Format);
        state = CardMenuScreen::PromptFormat;
        unmount = false;
        break;
    case Broken:
        self->Show(0x21);
        state = CardMenuScreen::PromptFormat;
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 HandleCardMenuFormatError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case Fatal:
        ShowError(self, 0xB, 0x1E);
        state = CardMenuScreen::WaitDialog;
        break;
    case IOError:
        ShowError(self, 0xB, 0x1E);
        state = CardMenuScreen::WaitDialog;
        break;
    case NoCard:
        self->Show(3);
        state = CardMenuScreen::WaitDialog;
        break;
    case Busy:
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 HandleCardMenuFileOpenError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case Fatal:
        ShowError(self, 0xF, 0x2C);
        state = CardMenuScreen::WaitDialog;
        break;
    case NoCard:
        self->Show(CardMenuScreen::NoCard);
        state = CardMenuScreen::WaitDialog;
        break;
    case Busy:
        unmount = false;
        break;
    case Broken:
        self->Show(0x21);
        state = CardMenuScreen::PromptFormat;
        unmount = false;
        break;
    case NoFile:
    case NoPermission:
        switch (self->mode) {
        case CardMenuScreen::Save:
        case CardMenuScreen::SystemSave:
            state = CardMenuScreen::CheckSpace;
            break;
        case CardMenuScreen::Load:
            self->Show(0x12);
            state = CardMenuScreen::WaitDialog;
            break;
        }
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 HandleCardMenuFileCreationError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case Fatal:
    case NameTooLong:
    case Exists:
    case IOError:
        FailWrite(self);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    case Busy:
    case NoCard:
    case NoEntry:
    case InsufficientSpace:
        FailFile(self, 0x2A);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 HandleCardMenuFileWriteError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case Fatal:
    case IOError:
        FailWrite(self);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    case Busy:
    case NoCard:
    case NoFile:
    case NoPermission:
    case Limit:
    case Canceled:
        FailFile(self, 0x2A);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 HandleCardMenuFileStatusError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    bool unmount = true;
    switch (result) {
    case Fatal:
    case IOError:
        FailWrite(self);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    case Busy:
    case NoCard:
    case NoFile:
    case NoPermission:
        FailFile(self, 0x2A);
        state = CardMenuScreen::WaitDialog;
        unmount = false;
        break;
    }
    if (unmount) {
        MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    }
    return state;
}

s32 HandleCardMenuFileReadError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    switch (result) {
    case Fatal:
    case Busy:
    case NoCard:
    case NoFile:
    case NoPermission:
    case Limit:
    case Canceled:
        FailFile(self, 7);
        state = CardMenuScreen::WaitDialog;
        break;
    }
    MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    return state;
}

s32 HandleCardMenuSlotSaveError(CardMenuScreen* self, s32 result) {
    s32 state = self->state;
    switch (result) {
    case Fatal:
    case IOError:
    case Canceled:
        FailWrite(self);
        state = CardMenuScreen::WaitDialog;
        break;
    case Busy:
    case NoCard:
    case NoFile:
    case NoPermission:
    case Limit:
        FailFile(self, 6);
        state = CardMenuScreen::WaitDialog;
        break;
    }
    MemoryCards::UnmountMemoryCard(self->cards, self->channel);
    return state;
}
}
} // namespace CardErrors

extern "C" void SetAsciiKeyFlag(s32, s32);

#ifdef AWL_HOST
typedef CardMenuScreen CardMenu;
#else
struct MenuRequest;

struct MenuController {
    MenuController();
    virtual ~MenuController();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    u8 data[0x1C];
};

struct CardMenu : CardMenuLayout<0x140, MenuController> {
    CardMenu();
    virtual ~CardMenu();
    s32 BeginUpdate(u32);
    void OnStart(const MenuRequest&);
    void OnFinish(const s32&);
    void Open(s32, s32, s32, s32);
};

#endif

// The three subclasses are identified by the mode set in their constructor.
struct CardMenu1 : CardMenu {
    CardMenu1();
    virtual ~CardMenu1();
};

CardMenu1::CardMenu1() {
    mode = Save;
}

CardMenu1::~CardMenu1() {}

struct CardMenu0 : CardMenu {
    CardMenu0();
    virtual ~CardMenu0();
};

CardMenu0::CardMenu0() {
    mode = Load;
}

CardMenu0::~CardMenu0() {
    SetAsciiKeyFlag(0x66, 1);
}

struct CardMenu2 : CardMenu {
    CardMenu2();
    virtual ~CardMenu2();
    virtual void Queue();
};

CardMenu2::CardMenu2() {
    mode = SystemSave;
}

CardMenu2::~CardMenu2() {}

#ifdef AWL_HOST
#include "game/Memory.h"
#include "wlp1/SystemScene.h"

Task* CreateCardLoadMenu() {
    return new ("SceneConsoleSystem.cpp", 0xFD) CardMenu0;
}

Task* CreateCardSaveMenu(const char* file, s32 line) {
    return new (file, line) CardMenu1;
}

Task* CreateSystemSaveMenu() {
    return new ("SceneConsoleSystem.cpp", 0x104) CardMenu2;
}
#endif
