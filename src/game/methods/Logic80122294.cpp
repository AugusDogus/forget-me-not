#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
struct ConversationWindow;
struct Text;
#endif

extern "C" {
extern s32 lbl_8034935C;
#ifdef AWL_HOST
extern u32 messageValues[3];
extern ConversationWindow* gDialogTask;
extern Text* gMessageBank;
const u8* GetMessageText(Text*, u8 bank, u32 index);
void SetDialogueString(ConversationWindow*, s32 slot, const u8* text);
void SetDialogueNumber(ConversationWindow*, s32 slot, s32 value);
#else
extern s32 messageValues[6];
extern void* gDialogTask;
extern u8* gSaveGame;
const u8* GetSavedName(void* data, s32 index);
extern void* gMessageBank;
const u8* GetMessageText(void* data, u32 bank, u32 index);
void* SetDialogueString(void* message, s32 slot, const u8* text);
void* SetDialogueNumber(void* message, s32 slot, s32 value);
#endif
}

extern "C" void SetResidentDialogueArguments(s32 actor, s32 group) {
#ifdef AWL_HOST
    ConversationWindow* message = gDialogTask;
    Text* data = gMessageBank;
#else
    void* message = gDialogTask;
    void* data = gMessageBank;
#endif
    switch (group) {
    case 0:
    case 1:
    case 2:
    default:
        return;
    case 3:
        SetDialogueString(message, 0, GetMessageText(data, 68, lbl_8034935C));
        SetDialogueNumber(message, 1, messageValues[0]);
        SetDialogueNumber(message, 2, messageValues[1]);
        SetDialogueNumber(message, 3, messageValues[2]);
        break;
    case 77:
    case 78:
    case 79:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
#ifdef AWL_HOST
        SetDialogueString(message, 0, GetSavedName(&gSaveGame->names, 55));
#else
        SetDialogueString(message, 0, GetSavedName(gSaveGame + 0x11D00, 55));
#endif
        break;
    case 87:
    case 88:
    case 89:
    case 90:
    case 91:
    case 92:
    case 93:
    case 94:
    case 95:
    case 96:
    case 97:
    case 98:
    case 99:
    case 100:
    case 101:
    case 102:
    case 103:
    case 104:
    case 105:
    case 106:
    case 107:
    case 108:
    case 109:
    case 110:
    case 111:
    case 112:
    case 113:
    case 114:
    case 115:
    case 116:
    case 117:
    case 118:
    case 119:
    case 120:
    case 121:
    case 122:
    case 123:
    case 124:
    case 125:
    case 126:
#ifdef AWL_HOST
        SetDialogueString(message, 0, GetMessageText(data, 68, SavedResident(gSaveGame, actor)->previousItem));
#else
        SetDialogueString(message, 0,
                    GetMessageText(data, 68,
                                *reinterpret_cast<const s16*>(
                                    SavedResident(gSaveGame, actor)->field00 + 0x14)));
#endif
        break;
    }
}
