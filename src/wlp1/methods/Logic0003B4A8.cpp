#include "game/Virtual.h"

// Resolve the lower slots before CodeWarrior instantiates the full menu interface.
typedef char CheckMenuPrefixSize[sizeof(VirtualSlots<0x10, 0xB0>) == 0x10 + sizeof(void*) ? 1 : -1];

#ifdef AWL_HOST
#include "wlp1/CardConsole.h"
#endif

namespace CardMessages {
#ifdef AWL_HOST
typedef CardConsole::Menu Menu;
#else
struct Menu : VirtualSlots<0x10, 0x14C> {
    virtual void Show(s32 message, s32 mode, s32 flag, s32 width) = 0;
};

#endif

struct Request {
    u32 kind;
    s32 channel;
    s32 slot;
};

extern "C" {
extern void* gDialogTask;
extern void* gMessageBank;
const void* GetMessageText(void*, s32, s32);
void SetDialogueString(void*, s32, const void*);
void SetDialogueNumber(void*, s32, s32);
}

inline void SetChannel(void* formatter, void* messages, s32 channel) {
    SetDialogueString(formatter, 0, GetMessageText(messages, 0x41, 0x122 + channel));
}

extern "C" void ShowCardMenuMessage(Menu* menu, const Request* request) {
    void* formatter = gDialogTask;
    void* messages = gMessageBank;
    s32 channel = request->channel;
    s32 slot = request->slot;
    switch (request->kind) {
    case 0:
        break;
    case 1:
        SetChannel(formatter, messages, channel);
        menu->Show(0x79, 0, 0, 0x70);
        break;
    case 2:
        SetChannel(formatter, messages, channel);
        menu->Show(0x7A, 0, 0, 0x70);
        break;
    case 3:
        SetChannel(formatter, messages, channel);
        menu->Show(0x7B, 0, 1, 0x70);
        break;
    case 4:
        menu->Show(0x82, 0, 1, 0x70);
        break;
    case 5:
        SetChannel(formatter, messages, channel);
        SetDialogueNumber(formatter, 0, slot);
        menu->Show(0x86, 0, 1, 0x70);
        break;
    case 6:
        SetChannel(formatter, messages, channel);
        menu->Show(0x87, 0, 0, 0x70);
        break;
    case 7:
        SetChannel(formatter, messages, channel);
        menu->Show(0x88, 0, 0, 0x70);
        break;
    case 8:
        SetChannel(formatter, messages, channel);
        menu->Show(0xA4, 0, 1, 0x70);
        break;
    case 9:
        SetChannel(formatter, messages, channel);
        menu->Show(0xA5, 0, 1, 0x70);
        break;
    case 10:
        SetChannel(formatter, messages, channel);
        menu->Show(0xA6, 0, 1, 0x70);
        break;
    case 11:
        SetChannel(formatter, messages, channel);
        menu->Show(0xA7, 0, 1, 0x70);
        break;
    case 12:
        menu->Show(0xA9, 0, 1, 0x70);
        break;
    case 13:
        SetChannel(formatter, messages, channel);
        SetDialogueNumber(formatter, 0, slot);
        menu->Show(0xAA, 0, 1, 0x70);
        break;
    case 14:
        SetChannel(formatter, messages, channel);
        SetDialogueNumber(formatter, 0, slot);
        menu->Show(0xAB, 0, 1, 0x70);
        break;
    case 15:
        SetChannel(formatter, messages, channel);
        menu->Show(0xAC, 0, 1, 0x70);
        break;
    case 16:
        SetChannel(formatter, messages, channel);
        menu->Show(0xAD, 0, 1, 0x70);
        break;
    case 17:
        SetChannel(formatter, messages, channel);
        menu->Show(0xAE, 0, 1, 0x70);
        break;
    case 18:
        SetChannel(formatter, messages, channel);
        menu->Show(0xAF, 0, 1, 0x70);
        break;
    case 19:
        menu->Show(0x8A, 1, 1, 0x70);
        break;
    case 20:
        SetChannel(formatter, messages, channel);
        menu->Show(0x8B, 1, 1, 0x70);
        break;
    case 21:
        menu->Show(0x8C, 1, 1, 0x70);
        break;
    case 22:
        SetChannel(formatter, messages, channel);
        menu->Show(0x8E, 1, 1, 0x70);
        break;
    case 23:
        menu->Show(0x8F, 1, 1, 0x70);
        break;
    case 24:
        menu->Show(0x90, 0, 1, 0x70);
        break;
    case 25:
        SetChannel(formatter, messages, channel);
        menu->Show(0x91, 0, 1, 0x70);
        break;
    case 26:
    case 27:
    case 28:
    case 29:
        SetChannel(formatter, messages, channel);
        menu->Show(0x92, 0, 1, 0x70);
        break;
    case 30:
        SetChannel(formatter, messages, channel);
        menu->Show(0x93, 0, 1, 0x70);
        break;
    case 31:
        SetChannel(formatter, messages, channel);
        SetDialogueNumber(formatter, 0, slot);
        menu->Show(0x94, 0, 1, 0x70);
        break;
    case 32:
        SetChannel(formatter, messages, channel);
        SetDialogueNumber(formatter, 0, slot);
        menu->Show(0x95, 0, 1, 0x70);
        break;
    case 33:
        SetChannel(formatter, messages, channel);
        menu->Show(0x96, 0, 1, 0x70);
        break;
    case 34:
    case 35:
    case 36:
    case 37:
        SetChannel(formatter, messages, channel);
        menu->Show(0x97, 0, 1, 0x70);
        break;
    case 38:
        menu->Show(0x99, 0, 1, 0x70);
        break;
    case 39:
        menu->Show(0x9C, 0, 1, 0x70);
        break;
    case 40:
        SetChannel(formatter, messages, channel);
        menu->Show(0x9D, 0, 1, 0x70);
        break;
    case 41:
        SetChannel(formatter, messages, channel);
        menu->Show(0x9E, 0, 1, 0x70);
        break;
    case 42:
        SetChannel(formatter, messages, channel);
        menu->Show(0x9F, 0, 1, 0x70);
        break;
    case 43:
        SetChannel(formatter, messages, channel);
        menu->Show(0xA1, 0, 1, 0x70);
        break;
    case 44:
        SetChannel(formatter, messages, channel);
        menu->Show(0xA3, 0, 1, 0x70);
        break;
    }
}
} // namespace CardMessages
