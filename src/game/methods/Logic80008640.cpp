#include "game/GameTime.h"
#include "game/Item.h"
#include "game/Singleton.h"

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#include "game/MessagePlayer.h"

extern "C" {
extern ConversationWindow* gDialogTask;
bool TryOpenDialogueWindow(ConversationWindow*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetDialogueArgument(ConversationWindow*, s32, u32);
}

static s32 ShowItem(s32 id) {
    SetDialogueArgument(gDialogTask, 0, id);
    TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x1D6, -1, 0x70, 0, NULL);
    return 0;
}

s32 MapItemStates::OpenMapItemDialogue() {
    return ShowItem(static_cast<MapItemEntity*>(this)->data->id);
}

s32 MapItemStates::OpenMapDropDialogue() {
    return ShowItem(static_cast<StoredItem*>(this)->data->id);
}
#else
struct ItemData {
    s32 id;
    u8 field04[0x1C];
    GameTime time;

    ItemId Id() const {
        return static_cast<ItemId>(id);
    }
};

struct ItemHandle;

struct ItemStates {
    u8 field00[0x14];
    ItemHandle* handle;
    u8 field18[0xB8];
    ItemData* data;
    s32 state;
    u8 fieldD8[0x2C];
    bool active;
};

struct ItemDialog {
    u8 field00[0x48];
    s32 status;
};

extern "C" {
extern ItemDialog* gDialogTask;
bool TryOpenDialogueWindow(ItemDialog*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void* SetDialogueArgument(ItemDialog*, s32, s32);

static inline void ShowItem(ItemStates* self) {
    ItemDialog* dialog = Singleton<ItemDialog, &gDialogTask>::Instance();
    SetDialogueArgument(dialog, 0, self->data->Id());
    TryOpenDialogueWindow(dialog, 1, 0x33, 0x1D6, -1, 0x70, 0, NULL);
}

void OpenMapItemDialogue(ItemStates* self) {
    ShowItem(self);
}

void OpenMapDropDialogue(ItemStates* self) {
    ShowItem(self);
}
}
#endif
