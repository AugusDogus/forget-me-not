#include "game/Field.h"
#include "game/Item.h"
#include "game/RoomActors.h"
#include "game/ScreenEffect.h"

struct GiftItem {
    explicit GiftItem(s32 id) : data(itemTable) {
        data = &itemTable[id];
    }

    s32 Group() const;

    const ItemInfo* data;
};

struct ActorAction;

extern "C" {
extern u8* gSaveGame;
extern u8* gEventManager;
extern void* gSoundManager;
extern u8 lbl_802FBBFC[];
extern const s32 residentGiftMenuItems[6];
extern u8 showDialogueMoneyPanel;
extern s32 returnGift;

s32 SpouseIndex(s32 actor);
s32 ChangeResidentValue(ResidentSave* resident, s32 index, s32 amount);
s16 SetReceivedItem(ResidentSave* resident, s32 item);
s32 PlayEventActorAction(ActorAction* action, s32 type);
void PlayEventActorAnimation(ActorAction* action, s32 type);
void SetEventActorMotionCycles(ActorAction* action, s32 state);
void SetEventActorHeldItem(ActorAction* action, s32 item);
void BeginReportSession(void* state);
void SetReportResult(void* state, s32 index);
s32 TryOpenPagedItemMenu(void* menu, s32 count, const s32* options, s32 first, bool enable, bool wrap, f32 x,
                f32 y);
void ResetEventScene(void* state);
s32 TryStartEventById(void* state, s32 event, s32 first, s32 second);
void SetGiftFlag(void* flags, s32 flag);
void ChangeSpouseValue(void* state, s32 amount);
void SetMusicAndEffectsVolume(s32 handle, s32 level, s32 duration);
}

static inline void AdjustFriendship(s32 actor, s32 amount) {
    ChangeResidentValue(SavedResident(gSaveGame, actor), 0, amount);
}

static inline void AdjustAffection(s32 actor, s32 amount) {
    s32 index = SpouseIndex(actor);
    ChangeSpouseValue(gSaveGame + 0x14AF0 + index * 0x20, amount);
}

static inline void GiveItem(ActorAction* player) {
    PlayEventActorAnimation(player, 30);
    SetEventActorMotionCycles(player, 1);
}

static inline void AcceptGift(s32 actor, ActorAction* player, ActorAction* recipient) {
    GiveItem(player);
    PlayEventActorAction(recipient, 0);
    SetEventActorMotionCycles(recipient, 1);
    switch (GiftItem(Field<s32>(gSaveGame, 0x11CC4)).Group()) {
    case 1:
    case 3:
    case 4:
        SetReceivedItem(SavedResident(gSaveGame, actor), Field<s32>(gSaveGame, 0x11CC4));
        break;
    }
}

static inline void GiveReturnGift(s32 actor, ActorAction* recipient) {
    switch (actor) {
    case 17:
        returnGift = 0x4F3;
        SetGiftFlag(gSaveGame + 0x12078, 0x13F);
        break;
    case 20:
        returnGift = 0x46A;
        SetGiftFlag(gSaveGame + 0x12078, 0x140);
        break;
    case 11:
        returnGift = 0x46B;
        SetGiftFlag(gSaveGame + 0x12078, 0x13E);
        break;
    case 28:
        returnGift = 0x46C;
        SetGiftFlag(gSaveGame + 0x12078, 0x142);
        break;
    case 9:
        returnGift = 0x46D;
        SetGiftFlag(gSaveGame + 0x12078, 0x13D);
        break;
    case 23:
        returnGift = 0x46E;
        SetGiftFlag(gSaveGame + 0x12078, 0x141);
        break;
    }
    SetEventActorHeldItem(recipient, returnGift);
    PlayEventActorAction(recipient, 4);
    SetEventActorMotionCycles(recipient, 1);
}

static inline void FadeOut(const GXColor& color) {
    gScreenEffects->fade.Start(color, 1.0f, true, false);
    SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 0, 1000);
}

static inline void StartEvent() {
    u8* state = gSaveGame + 0x14C04;
    if (!Field<u8>(state, 0x131)) {
        BeginReportSession(state);
    }
}

extern "C" s32 ApplyResidentDialogueAction(s32 actor, s32 action, ActorAction* player, ActorAction* recipient) {
    s32 result = action;
    switch (action) {
    case 2:
        AdjustFriendship(actor, 1);
        result = 0;
        break;
    case 3:
        AdjustFriendship(actor, 2);
        result = 0;
        break;
    case 4:
        AdjustFriendship(actor, 3);
        result = 0;
        break;
    case 5:
        AdjustFriendship(actor, 4);
        result = 0;
        break;
    case 6:
        AdjustFriendship(actor, 5);
        result = 0;
        break;
    case 7:
        AdjustFriendship(actor, -1);
        result = 0;
        break;
    case 8:
        AdjustFriendship(actor, -2);
        result = 0;
        break;
    case 9:
        AdjustFriendship(actor, -3);
        result = 0;
        break;
    case 10:
        AdjustFriendship(actor, -4);
        result = 0;
        break;
    case 11:
        AdjustFriendship(actor, -5);
        result = 0;
        break;
    case 12:
        break;
    case 13:
        AdjustFriendship(actor, 1);
        break;
    case 14:
        AdjustFriendship(actor, 2);
        break;
    case 15:
        AdjustFriendship(actor, 3);
        break;
    case 16:
        AdjustFriendship(actor, 4);
        break;
    case 17:
        AdjustFriendship(actor, 5);
        break;
    case 18:
        AdjustFriendship(actor, -1);
        break;
    case 19:
        AdjustFriendship(actor, -2);
        break;
    case 20:
        AdjustFriendship(actor, -3);
        break;
    case 21:
        AdjustFriendship(actor, -4);
        break;
    case 22:
        AdjustFriendship(actor, -5);
        break;
    case 23:
        AdjustAffection(actor, 1);
        AdjustFriendship(actor, 2);
        break;
    case 24:
        AdjustAffection(actor, 2);
        AdjustFriendship(actor, 2);
        break;
    case 25:
        AcceptGift(actor, player, recipient);
        break;
    case 26:
        AcceptGift(actor, player, recipient);
        AdjustFriendship(actor, 1);
        break;
    case 27:
        AcceptGift(actor, player, recipient);
        AdjustFriendship(actor, 2);
        break;
    case 28:
        AcceptGift(actor, player, recipient);
        AdjustFriendship(actor, 3);
        break;
    case 29:
        AcceptGift(actor, player, recipient);
        AdjustFriendship(actor, 4);
        break;
    case 30:
        AcceptGift(actor, player, recipient);
        AdjustFriendship(actor, 5);
        break;
    case 31:
        AcceptGift(actor, player, recipient);
        AdjustAffection(actor, 1);
        AdjustFriendship(actor, 1);
        break;
    case 32:
        AcceptGift(actor, player, recipient);
        AdjustAffection(actor, 2);
        AdjustFriendship(actor, 1);
        break;
    case 33:
        AcceptGift(actor, player, recipient);
        AdjustAffection(actor, 2);
        AdjustFriendship(actor, 3);
        break;
    case 34:
        AcceptGift(actor, player, recipient);
        AdjustAffection(actor, 3);
        AdjustFriendship(actor, 3);
        break;
    case 35:
        GiveItem(player);
        AdjustFriendship(actor, 3);
        if (Field<s32>(gSaveGame, 0x12194) < 15) {
            if (Field<s32>(gSaveGame, 0x12194) < 3) {
                Field<s32>(gSaveGame, 0x12194) = 0;
            } else {
                Field<s32>(gSaveGame, 0x12194) -= 3;
            }
        } else {
            Field<s32>(gSaveGame, 0x12194) = 14;
        }
        break;
    case 41:
        GiveReturnGift(actor, recipient);
        break;
    case 42:
        GiveReturnGift(actor, recipient);
        AdjustFriendship(actor, 1);
        break;
    case 43:
        GiveReturnGift(actor, recipient);
        AdjustFriendship(actor, 2);
        break;
    case 44:
        GiveReturnGift(actor, recipient);
        AdjustFriendship(actor, 3);
        break;
    case 45:
        GiveReturnGift(actor, recipient);
        AdjustFriendship(actor, 4);
        break;
    case 46:
        GiveReturnGift(actor, recipient);
        AdjustFriendship(actor, 5);
        break;
    case 47: {
        const GXColor black = {0, 0, 0, 255};
        FadeOut(black);
        break;
    }
    case 48: {
        const GXColor black = {0, 0, 0, 255};
        FadeOut(black);
        break;
    }
    case 49: {
        const GXColor black = {0, 0, 0, 255};
        FadeOut(black);
        AdjustFriendship(actor, 2);
        break;
    }
    case 50:
        ResetEventScene(gEventManager + 0x60);
        TryStartEventById(gEventManager, 388, 0, 0);
        result = 0;
        break;
    case 51:
        AdjustAffection(actor, 1);
        result = 0;
        break;
    case 52:
        AdjustAffection(actor, 2);
        result = 0;
        break;
    case 53:
        AdjustAffection(actor, 3);
        result = 0;
        break;
    case 54:
        AdjustAffection(actor, 4);
        result = 0;
        break;
    case 55:
        AdjustAffection(actor, 5);
        result = 0;
        break;
    case 56:
        AdjustAffection(actor, -1);
        AdjustFriendship(actor, -1);
        result = 0;
        break;
    case 57:
        AdjustAffection(actor, 1);
        AdjustFriendship(actor, 1);
        result = 0;
        break;
    case 58:
        AdjustAffection(actor, 1);
        AdjustFriendship(actor, 2);
        result = 0;
        break;
    case 59:
        AdjustAffection(actor, 1);
        AdjustFriendship(actor, 3);
        result = 0;
        break;
    case 60:
        AdjustAffection(actor, 2);
        AdjustFriendship(actor, 1);
        result = 0;
        break;
    case 61:
        AdjustAffection(actor, 2);
        AdjustFriendship(actor, 2);
        result = 0;
        break;
    case 62:
        AdjustAffection(actor, 2);
        AdjustFriendship(actor, 3);
        result = 0;
        break;
    case 63:
        AdjustAffection(actor, 3);
        AdjustFriendship(actor, 1);
        result = 0;
        break;
    case 64:
        AdjustAffection(actor, 3);
        AdjustFriendship(actor, 2);
        result = 0;
        break;
    case 65:
        AdjustAffection(actor, 3);
        AdjustFriendship(actor, 3);
        result = 0;
        break;
    case 66:
        AdjustAffection(actor, 5);
        AdjustFriendship(actor, 3);
        result = 0;
        break;
    case 67:
        StartEvent();
        AdjustFriendship(actor, 1);
        result = 0;
        break;
    case 68:
        StartEvent();
        AdjustFriendship(actor, 2);
        result = 0;
        break;
    case 69:
        if (Field<s32>(gSaveGame, 0x11CC4) == 0 && Field<s32>(gSaveGame, 0x11CC8) == 0) {
            showDialogueMoneyPanel = 1;
            TryOpenPagedItemMenu(lbl_802FBBFC, 6, residentGiftMenuItems, 0, true, false, -230.0f, -40.0f);
        } else {
            result = 0;
        }
        break;
    case 70:
        SetReportResult(gSaveGame + 0x14C04, 0);
        result = 0;
        break;
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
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
    case 127:
    case 128:
    case 129:
    case 130:
    case 131:
    case 132:
    case 133:
    case 134:
    case 135:
    case 136:
    case 137:
    case 138:
    case 139:
    case 140:
    case 141:
        result = 0;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
