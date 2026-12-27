#include "game/Field.h"
#include "game/Virtual.h"

struct MessageHandler : VirtualSlots<0, 0x1C> {
    virtual void Invoke(s32 id, s32, s32, s32) = 0;
};

#ifndef AWL_HOST
extern "C" void ShowAlarmMenuMessage(void* self, const s32* id) {
    Field<MessageHandler*>(self, 0x4C)->Invoke(*id, 0, 0, 0x70);
}
#endif

extern "C" void ShowAssetsMenuMessage(void* self, const s32* id) {
    Field<MessageHandler*>(self, 0x4C)->Invoke(*id, 0, 0, 0x70);
}

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "wlp1/Calendar.h"

extern "C" {
extern ConversationWindow* gDialogTask;
void SetDialogueString(ConversationWindow*, s32, const u8*);
}

void CalendarScreen::OnStart(const MenuRequest& selection) {
    if (selection.type == 1) {
        SetDialogueString(gDialogTask, 0, GetTextBufferData(&days[selection.message].text));
        Open(0xC6, 0, 1, 0x70);
    }
}
#else
struct MessageItem {
    u8 data[0x40C];
};

struct MessageList {
    u8 prefix[0x4C];
    MessageHandler* handler;
    u8 data[0x634 - 0x50];
    MessageItem items[10];
};

struct MessageSelection {
    s32 kind;
    s32 index;
};

extern "C" {
extern u8* gDialogTask;
u32 GetTextBufferData(const void* item);
void SetDialogueString(void* message, s32 slot, u32 value);

void ShowCalendarMessage(MessageList* self, const MessageSelection* selection) {
    u8* message = gDialogTask;
    switch (selection->kind) {
    case 1:
        SetDialogueString(message, 0, GetTextBufferData(&self->items[selection->index]));
        self->handler->Invoke(0xC6, 0, 1, 0x70);
        break;
    }
}
}
#endif
