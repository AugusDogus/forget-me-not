#include "game/Item.h"
#ifdef AWL_HOST
#include "game/RucksackWindow.h"
#include "game/SaveGame.h"
#include "game/MessagePlayer.h"
typedef ConversationWindow ItemMessages;
extern "C" {
extern ItemMessages* gDialogTask;
#else
#include "game/RucksackMenu.h"

struct RucksackMenu : RucksackMenuView {
    virtual void Notify(MessageRequest*);
    virtual void ClearRequest(MessageRequest*);
    virtual void Show(s32, s32, s32, s32);
    virtual void FinishRequest(MessageRequest*, s32);
    virtual void FinishClear(MessageRequest*);
};

struct ItemMessages {
    u8 fields[0x58];
    s32 mode;
};

struct ItemStorage {
    u8 unknown[0x27E4C];
    s16 quantity[4];
};

extern "C" {
extern ItemMessages* gDialogTask;
extern ItemStorage* gSaveGame;
#endif
s32 GetBaseToolId(s32);
#ifdef AWL_HOST
void SetDialogueNumber(ItemMessages*, s32, s32);
bool TryOpenDialogueWindow(ItemMessages*, s32, s32, u32, s32, s32, u8, void (*)(u32));
const u8* GetItemName(u32);
void SetDialogueString(ItemMessages*, s32, const u8*);
void SetMenuIconSize(MenuIcon*, s32);
#else
void* SetDialogueNumber(ItemMessages*, s32, s32);
bool TryOpenDialogueWindow(ItemMessages*, s32, s32, u32, s32, s32, s32, void (*)(u32));
const u8* GetItemName(u32);
void SetDialogueString(ItemMessages*, s32, const u8*);
void SetMenuIconItem(ItemIcon*, s32);
void SetMenuIconSize(ItemIcon*, s32);
#endif
}

static inline ItemMessages* Messages() {
    return gDialogTask;
}

#ifdef AWL_HOST
struct MessageRequest {
    s32 id, item, value;
    bool pending;
};

void RucksackMenu::OnStart(const MenuRequest& event) {
    MessageRequest data = {event.type, event.message, event.value, event.pending};
    Notify(&data);
}
#endif

void RucksackMenu::Notify(MessageRequest* request) {
    s32 style;
    ItemMessages* messages = Messages();
    u8 index = selected->id;
    if (index >= 15 && index != RucksackButton::Hand) {
        style = -0xD0;
    } else {
        style = 0x70;
    }
    if (request->id & 0x10000000) {
#ifdef AWL_HOST
        messages->dialog.kind = 2;
#else
        messages->mode = 2;
#endif
        Show(request->id, 0, 0, style);
        SetMenuIconItem(&preview, request->id & ~0x10000000);
        SetMenuIconSize(&preview, 3);
    }
    if (request->id & 0x20000000) {
#ifdef AWL_HOST
        messages->dialog.kind = 2;
#else
        messages->mode = 2;
#endif
        Show(request->id, 0, 0, 0x70);
    }
    if (request->id & 0x1000000) {
        switch (request->id) {
        case 0x1000000:
            SetDialogueString(messages, 0, GetItemName(request->item));
            Show(0, 0, 0, style);
            break;
        case 0x1000001:
            SetDialogueString(messages, 0, GetItemName(request->item));
            Show(1, 0, 0, style);
            break;
        case 0x1000002:
            SetDialogueString(messages, 0, GetItemName(request->item));
            Show(2, 0, 0, style);
            break;
        case 0x1000003:
            Show(3, 0, 0, style);
            break;
        }
    }
#ifdef AWL_HOST
    FinishRequest(request->id, style);
#else
    FinishRequest(request, style);
#endif
}

#ifdef AWL_HOST
void RucksackMenu::OnFinish(const s32& event) {
    if (event & 0x10000000) {
        SetMenuIconItem(&preview, 0);
        SetMenuIconSize(&preview, 0);
    }
    FinishClear(event);
    gDialogTask->dialog.kind = 0;
}
#endif

void RucksackMenu::Show(s32 id, s32 option, s32 state, s32 offset) {
    ItemMessages* messages = Messages();
    s32 bank = 0x29;
    if (id & 0x10000000) {
        id &= ~0x10000000;
        bank = 0x3B;
        if (int(itemTable[id].category) == 3) {
            // Tool variants share a counter with the corresponding base item.
            s32 key = GetBaseToolId(id);
            s32 index = key - 0x4EC;
#ifdef AWL_HOST
            SetDialogueNumber(messages, 0, gSaveGame->counts[index]);
#else
            SetDialogueNumber(messages, 0, gSaveGame->quantity[index]);
#endif
        }
    }
    if (id & 0x20000000) {
        id &= ~0x20000000;
    }
    TryOpenDialogueWindow(messages, 1, bank, id, -1, offset, option, NULL);
#ifdef AWL_HOST
    mode = state;
#else
    dialog->state.mode = state;
#endif
}
