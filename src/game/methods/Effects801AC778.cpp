#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#include "game/LinkManager.h"
#include "game/SaveGame.h"

struct ConversationWindow;
extern "C" {
extern ConversationWindow* gDialogTask;
void CloseDialogueWindow(ConversationWindow*);
void ApplyIncomingLinkData(LinkPacket*, u8*);
void CommitLinkBonusFlags();

s32 BeginLinkManagerUpdate(LinkManager* self, u32) {
    self->link->Step();
    if (self->finished || !self->link->Done()) {
        return 0;
    }
    self->finished = true;
    CloseDialogueWindow(gDialogTask);
    self->result = self->link->Result();
    if (self->result == 0) {
        ApplyIncomingLinkData(self->packet, self->categories);
        u32 percent = gSaveGame->linkPoints * 100u / 40;
        self->rank = percent < 100 ? percent / 20 : 5;
        CommitLinkBonusFlags();
        TryOpenDialogueWindow(gDialogTask, 0, 0, 3, -1, 0x70, 0, NULL);
    } else if (self->result != 2 && self->result != 3) {
        self->result = 1;
    }
    return 0;
}
}
#else
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
void CloseDialogueWindow(s32);
s32 ApplyIncomingLinkData(s32, void*);
void CommitLinkBonusFlags();
extern s32 gDialogTask;
extern u8* gSaveGame;

s32 BeginLinkManagerUpdate(u8* self) {
    s32 value;
    s32 value2;
    s32 value3;
    u32 value4;
    u8** value5;
    u8** value6;
    u8** value7;

    value5 = Field<u8**>(self, 0x54);
    reinterpret_cast<Method0<0x0, 0xc, s32>*>(value5)->Invoke();
    value6 = Field<u8**>(self, 0x54);
    if ((reinterpret_cast<Method0<0x0, 0x14, u8>*>(value6)->Invoke() != 0) &&
        (Field<u8>(self, 0x58) == 0)) {
        Field<u8>(self, 0x58) = 1U;
        value = gDialogTask;
        CloseDialogueWindow(value);
        Field<s32>(self, 0x60) = 0;
        Field<s32>(self, 0x64) = 0;
        value7 = Field<u8**>(self, 0x54);
        value2 = reinterpret_cast<Method0<0x0, 0x18, s32>*>(value7)->Invoke();
        switch (value2) {
        case 0:
            ApplyIncomingLinkData(Field<s32>(self, 0x50), self + 0x68);
            Field<s32>(self, 0x5C) = 0;
            value4 = (u32)(Field<s32>(gSaveGame, 0x299F8) * 0x64) / 40U;
            if (value4 < 0x14U) {
                value3 = 0;
            } else if (value4 < 0x28U) {
                value3 = 1;
            } else if (value4 < 0x3CU) {
                value3 = 2;
            } else if (value4 < 0x50U) {
                value3 = 3;
            } else if (value4 < 0x64U) {
                value3 = 4;
            } else {
                value3 = 5;
            }
            Field<s32>(self, 0x60) = value3;
            Field<s32>(self, 0x64) = 0;
            CommitLinkBonusFlags();
            TryOpenDialogueWindow(value, 0, 0, 3, -1, 0x70, 0, 0);
            break;
        default:
            Field<s32>(self, 0x5C) = 1;
            break;
        case 2:
            Field<s32>(self, 0x5C) = 2;
            break;
        case 3:
            Field<s32>(self, 0x5C) = 3;
            break;
        }
    }
    return 0;
}
}
#endif
