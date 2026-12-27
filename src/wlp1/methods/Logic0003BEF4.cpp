#include "game/Virtual.h"
#include "dolphin/types.h"
#include "game/Agc.h"
#include "game/Directions.h"
#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "wlp1/CardConsole.h"
#include "wlp1/SystemScreens.h"
#endif

namespace CardReplies {
#ifdef AWL_HOST
typedef CardConsole::Menu Menu;
typedef CardConsole::Reply Message;
#else
struct Request {
    s32 kind;
    s32 channel;
    s32 slot;
};

struct Message {
    u8 data[0x1C0];
    s32 choice;
};

struct Dialog : VirtualSlots<0, 0xC> {
    virtual void Show(s32 kind, s32 channel, s32 slot) = 0;
};

struct Menu : VirtualSlots<0x10, 0x7C> {
    virtual s32 Format() = 0;
    virtual void Reserved80() = 0;
    virtual void Reserved84() = 0;
    virtual void Reserved88() = 0;
    virtual void Reserved8C() = 0;
    virtual void Reserved90() = 0;
    virtual void Reserved94() = 0;
    virtual s32 Create() = 0;

    u8 data[0x4C - 0x14];
    Dialog* dialog;
    u8 views[0x3160 - 0x50];
    void* cards;
    void* file;
    u8 reserved[8];
    s32 mode;
    s32 state;
    s32 selection;
    s32 channel;
    u8 padding[0x31A4 - 0x3180];
    s32 transferred;
    s32 total;
    u8 data31AC[0x31B6 - 0x31AC];
    bool formatting;
    bool creating;
    bool skipStatus;

    void Ask(s32 kind, s32 slot = 0) {
        dialog->Show(kind, channel, slot);
    }

    void Choose(const Message* message, s32 yes, s32 no) {
        switch (message->choice) {
        case 0:
            state = yes;
            break;
        case 1:
            state = no;
            break;
        }
    }
};

#endif

extern "C" {
#ifdef AWL_HOST
extern ConversationWindow* gDialogTask;
#else
extern Message* gDialogTask;
#endif
void RequestResetToMenu();
s32 GetMemoryCardTransferredBytes(void*, s32);
#ifndef AWL_HOST
void UnmountMemoryCard(void*, s32);
#endif
void InitializeEmptySaveFile(void*);
}

inline void HandleSpace(Menu* menu, const Message* message, s32 kind) {
    switch (message->choice) {
    case 0:
        RequestResetToMenu();
        menu->state = 0x30;
        break;
    case 1:
        switch (menu->mode) {
        case 0:
        case 1:
            menu->Ask(kind);
            break;
        case 2:
            menu->Ask(0x1D);
            break;
        }
        break;
    }
}

#ifdef AWL_HOST
extern "C" void HandleCardMenuReply(Menu* menu, const s32& kind) {
    const Message answer = {gDialogTask->dialog.playback.menu.result};
    const Message* message = &answer;
#else
extern "C" void HandleCardMenuReply(Menu* menu, const Request* request) {
    Message* message = gDialogTask;
    s32 kind = request->kind;
#endif
    switch (kind) {
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 11:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        menu->state = 1;
        break;
    case 10:
        if (menu->mode == 2) {
            menu->state = 0x2D;
        } else {
            menu->state = 3;
        }
        break;
    case 9:
        menu->state = 4;
        break;
    case 12:
        menu->state = 0x1D;
        break;
    case 24:
        menu->Choose(message, 0x2E, 0x2D);
        break;
    case 25:
    case 33:
        switch (message->choice) {
        case 0:
            menu->state = menu->Format();
            break;
        case 1:
            switch (menu->mode) {
            case 1:
                menu->Ask(0x22);
                break;
            case 2:
                menu->Ask(0x1C);
                break;
            case 0:
                menu->state = 1;
                break;
            }
            menu->formatting = false;
            break;
        }
        break;
    case 26:
    case 27:
    case 28:
    case 29:
        switch (message->choice) {
        case 0:
            menu->state = 0x2E;
            break;
        case 1:
            switch (kind) {
            case 26:
                menu->Ask(0x1F, 0x2F);
                break;
            case 27:
                menu->Ask(0x20, 1);
                break;
            case 28:
                menu->Ask(0x19);
                break;
            case 29:
                menu->state = 0x2D;
                break;
            }
            break;
        }
        break;
    case 30:
        menu->Choose(message, 0x2E, 0x2D);
        break;
    case 31:
        HandleSpace(menu, message, 0x1A);
        break;
    case 32:
        HandleSpace(menu, message, 0x1B);
        break;
    case 34:
    case 35:
    case 36:
    case 37:
        switch (message->choice) {
        case 0:
            UnmountMemoryCard(menu->cards, menu->channel);
            if (menu->mode == 2) {
                menu->state = 0x2E;
            } else {
                menu->state = 3;
            }
            break;
        case 1:
            switch (kind) {
            case 34:
                menu->Ask(0x19);
                menu->formatting = false;
                break;
            case 35:
                menu->Ask(0x29);
                menu->creating = false;
                break;
            case 36:
                menu->Ask(0x2A);
                break;
            case 37:
                menu->Ask(0x2B);
                break;
            }
            break;
        }
        break;
    case 38:
        menu->Choose(message, 0x2D, 3);
        break;
    case 39:
        menu->Choose(message, 0x2E, 3);
        break;
    case 40:
        menu->Choose(message, 0x25, 0x1E);
        break;
    case 41:
        switch (message->choice) {
        case 0:
            menu->skipStatus = false;
            menu->state = menu->Create();
            break;
        case 1:
            switch (menu->mode) {
            case 0:
            case 1:
                menu->Ask(0x23);
                break;
            case 2:
                menu->Ask(0x1D);
                break;
            }
            menu->creating = false;
            break;
        }
        break;
    case 42:
        if (menu->mode == 2) {
            menu->state = 0x2D;
        } else {
            menu->state = 3;
        }
        break;
    case 43:
        switch (message->choice) {
        case 0:
            menu->transferred = GetMemoryCardTransferredBytes(menu->cards, menu->channel);
            menu->total = 0x62000;
            menu->Ask(0x17);
            InitializeEmptySaveFile(menu->file);
            menu->state = 0x11;
            break;
        case 1:
            menu->Ask(0x25);
            break;
        }
        break;
    case 44:
        menu->Choose(message, 0x2E, 0x2D);
        break;
    case 4:
    case 5:
        menu->state = 0x2E;
        break;
    }
}
} // namespace CardReplies

namespace TitleInput {
#ifdef AWL_HOST
typedef TitleScreen::Screen Menu;
#else
struct Point {
    f32 x, y;
};

struct Transform {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    Point position;
    f32 depth;
};

struct Menu {
    u8 prefix[0x2F4];
    Transform cursor;
    u8 views[0x578 - 0x308];
    Transform options[2];
    void* sound;
    u8 cameras[8];
    s32 state;
    s32 option;
    u8 data5B4[0xC];
    s32 action;
    s32 field5C4;
    s32 selection;
};
#endif

extern "C" {
s32 WrapTitleMenuOption(Menu*, s32, s32);
#ifndef AWL_HOST
void PlaySoundEffect(void*, s32, s32);
#endif
}

inline void Move(Menu* menu, s32 step) {
    menu->option = WrapTitleMenuOption(menu, menu->option, step);
#ifdef AWL_HOST
    MenuPoint option;
    menu->options[menu->option].GetPosition(option);
    Point point = {option.x, option.y};
    menu->cursor.SetPosition(&point);
#else
    Point point;
    menu->options[menu->option].GetPosition(point);
    menu->cursor.SetPosition(point);
#endif
    PlaySoundEffect(menu->sound, 1, 0);
}

extern "C" void HandleTitleMenuInput(Menu* menu, u32 pressed, u32 held) {
    if (pressed & 0x10000) {
        Move(menu, -1);
    } else if (pressed & 0x20000) {
        Move(menu, 1);
    } else if ((held & 0x100) || (held & 0x1000)) {
#ifdef AWL_HOST
        menu->next.mode = 0x20;
        menu->next.arg0 = menu->option;
#else
        menu->action = 0x20;
        menu->selection = menu->option;
#endif
        menu->state = 4;
        PlaySoundEffect(menu->sound, 3, 0);
    }
}
} // namespace TitleInput

namespace TitleResources {
Vec north = axisNorth;
Vec south = axisSouth;
Vec west = axisWest;
Vec east = axisEast;
#ifndef AWL_HOST
Agc graphics;
#endif
} // namespace TitleResources
