#include "game/Field.h"
#include "game/Item.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#endif

struct GiftItem {
    explicit GiftItem(s32 id) : data(itemTable) {
        data = &itemTable[id];
    }

    s32 Group() const;

    const ItemInfo* data;
};

#ifdef AWL_HOST
typedef Cast::Actor ActorAction;
static inline ChildStats* ChildData() { return &gSaveGame->childStats; }
static inline s32 HeldItem() { return gSaveGame->player.item; }
#else
struct ActorAction;
#define ChildData() (gSaveGame + 0x14A68)
#define HeldItem() Field<s32>(gSaveGame, 0x11CC4)
#endif
extern "C" {
#ifdef AWL_HOST
u32 ChangeResidentValue(ResidentSave*, s32 index, s32 amount);
void SetEventActorMotionCycles(ActorAction*, u32);
#else
extern u8* gSaveGame;
s32 ChangeResidentValue(ResidentSave*, s32 index, s32 amount);
s16 SetResidentReceivedItem(ResidentSave*, s32 item);
u32 GetChildSkillInterest(const void* stats, s32 index);
u32 GetChildAbilityPoints(const void* stats, s32 index);
u32 GetChildInterestPoints(const void* stats, s32 index);
void SetChildSkillInterest(void* stats, s32 index, u32 value);
void* SetChildAbilityPoints(void* stats, s32 index, u32 value);
void* SetChildInterestPoints(void* stats, s32 index, u32 value);
void SetEventActorMotionCycles(ActorAction* action, s32 state);
#endif
void AdjustResidentAffinity(s32 actor, s32 amount);
s32 PlayEventActorAction(ActorAction* action, s32 type);
void PlayEventActorAnimation(ActorAction* action, s32 type);
}

static inline void AdjustFriendship(s32 amount) {
    ChangeResidentValue(SavedResident(gSaveGame, 1), 0, amount);
}

static inline void AdjustAffinity(s32 amount) {
    AdjustResidentAffinity(1, amount);
}

static inline void AddAbility(s32 index, u32 amount) {
    u32 value = GetChildAbilityPoints(ChildData(), index);
    SetChildAbilityPoints(ChildData(), index, value + amount);
}

static inline void AddInterest(s32 index, u32 amount) {
    u32 value = GetChildInterestPoints(ChildData(), index);
    SetChildInterestPoints(ChildData(), index, value + amount);
}

static inline void AcceptGift(ActorAction* player, ActorAction* recipient) {
    PlayEventActorAnimation(player, 30);
    SetEventActorMotionCycles(player, 1);
    PlayEventActorAction(recipient, 0);
    SetEventActorMotionCycles(recipient, 1);
    switch (GiftItem(HeldItem()).Group()) {
    case 1:
    case 3:
    case 4:
        SetResidentReceivedItem(SavedResident(gSaveGame, 1), HeldItem());
        break;
    }
}

extern "C" s32 ApplyChildDialogueAction(u32 action, ActorAction* player, ActorAction* recipient) {
    s32 result = action;
    switch (action) {
    case 96:
        AdjustAffinity(1);
        result = 0;
        break;
    case 97:
        AdjustAffinity(2);
        result = 0;
        break;
    case 98:
        AdjustAffinity(3);
        result = 0;
        break;
    case 99:
        AdjustAffinity(4);
        result = 0;
        break;
    case 100:
        AdjustAffinity(5);
        result = 0;
        break;
    case 101:
        AdjustAffinity(10);
        result = 0;
        break;
    case 102:
        AdjustAffinity(20);
        result = 0;
        break;
    case 103:
        AdjustAffinity(-1);
        result = 0;
        break;
    case 104:
        AdjustAffinity(-2);
        result = 0;
        break;
    case 105:
        AdjustAffinity(-3);
        result = 0;
        break;
    case 106:
        AdjustAffinity(-4);
        result = 0;
        break;
    case 107:
        AdjustAffinity(-5);
        result = 0;
        break;
    case 108:
        AdjustAffinity(-10);
        result = 0;
        break;
    case 109:
        AdjustAffinity(-15);
        result = 0;
        break;
    case 110:
        AdjustAffinity(-20);
        result = 0;
        break;
    case 71:
        AdjustAffinity(2);
        AdjustFriendship(1);
        result = 0;
        break;
    case 72:
        AdjustAffinity(3);
        AdjustFriendship(1);
        result = 0;
        break;
    case 73:
        AdjustAffinity(5);
        AdjustFriendship(1);
        result = 0;
        break;
    case 74:
        AdjustAffinity(3);
        AdjustFriendship(2);
        result = 0;
        break;
    case 75:
        AdjustAffinity(5);
        AdjustFriendship(2);
        result = 0;
        break;
    case 76:
        AdjustAffinity(10);
        AdjustFriendship(1);
        result = 0;
        break;
    case 77:
        AdjustAffinity(10);
        AdjustFriendship(2);
        result = 0;
        break;
    case 78:
        AdjustAffinity(1);
        AddInterest(0, 90000);
        result = 0;
        break;
    case 79:
        AdjustAffinity(3);
        AddInterest(0, 90000);
        result = 0;
        break;
    case 80:
        AdjustAffinity(5);
        AddInterest(0, 90000);
        result = 0;
        break;
    case 81:
        AdjustAffinity(-3);
        AddInterest(0, 90000);
        result = 0;
        break;
    case 82:
        AdjustAffinity(-2);
        AdjustFriendship(-1);
        result = 0;
        break;
    case 83:
        AdjustAffinity(-3);
        AdjustFriendship(-1);
        result = 0;
        break;
    case 84:
        AdjustAffinity(-3);
        AdjustFriendship(-2);
        result = 0;
        break;
    case 85:
        AdjustAffinity(-4);
        AdjustFriendship(-1);
        result = 0;
        break;
    case 86:
        AdjustAffinity(-5);
        AdjustFriendship(-1);
        result = 0;
        break;
    case 87:
        AdjustAffinity(-6);
        AdjustFriendship(-2);
        result = 0;
        break;
    case 88:
        AdjustAffinity(-10);
        AdjustFriendship(-1);
        result = 0;
        break;
    case 89:
        AdjustAffinity(-10);
        AdjustFriendship(-2);
        result = 0;
        break;
    case 90:
        AdjustAffinity(-10);
        AdjustFriendship(-3);
        result = 0;
        break;
    case 91:
        AdjustAffinity(-10);
        AdjustFriendship(-5);
        result = 0;
        break;
    case 92:
        AdjustAffinity(-20);
        AdjustFriendship(-1);
        result = 0;
        break;
    case 93:
        AdjustAffinity(-20);
        AdjustFriendship(-2);
        result = 0;
        break;
    case 94:
        AdjustAffinity(-20);
        AdjustFriendship(-3);
        result = 0;
        break;
    case 95:
        AdjustAffinity(-20);
        AdjustFriendship(-5);
        result = 0;
        break;
    case 36:
        AcceptGift(player, recipient);
        AdjustAffinity(1);
        AdjustFriendship(1);
        break;
    case 37:
        AcceptGift(player, recipient);
        AdjustAffinity(3);
        AdjustFriendship(1);
        break;
    case 38:
        AcceptGift(player, recipient);
        AdjustAffinity(3);
        AdjustFriendship(2);
        break;
    case 39:
        AcceptGift(player, recipient);
        AdjustAffinity(5);
        AdjustFriendship(2);
        break;
    case 111:
        SetChildSkillInterest(ChildData(), 0, GetChildSkillInterest(ChildData(), 0) + 50);
        result = 0;
        break;
    case 40:
        AddInterest(0, 90000);
        break;
    case 112:
        AddInterest(1, 90000);
        result = 0;
        break;
    case 113:
        AddInterest(5, 90000);
        result = 0;
        break;
    case 114:
        AdjustFriendship(1);
        AddInterest(0, 5000);
        result = 0;
        break;
    case 115:
        AddInterest(4, 30000);
        AddInterest(0, 30000);
        result = 0;
        break;
    case 116:
        AddInterest(0, 5000);
        AddInterest(0, 5000);
        result = 0;
        break;
    case 117:
        AddInterest(0, 10000);
        AddInterest(0, 10000);
        result = 0;
        break;
    case 118:
        AddInterest(0, 15000);
        AddInterest(0, 15000);
        result = 0;
        break;
    case 119:
        AddInterest(0, 5000);
        AddInterest(5, 5000);
        result = 0;
        break;
    case 120:
        AddInterest(0, 15000);
        AddInterest(5, 15000);
        result = 0;
        break;
    case 121:
        AddInterest(0, 10000);
        result = 0;
        break;
    case 122:
        AddInterest(0, 20000);
        result = 0;
        break;
    case 123:
        AddInterest(0, 30000);
        result = 0;
        break;
    case 124:
        AddInterest(0, 50000);
        result = 0;
        break;
    case 125:
        AddInterest(0, 3000);
        result = 0;
        break;
    case 126:
        AddInterest(0, 10000);
        result = 0;
        break;
    case 127:
        AddInterest(0, 20000);
        result = 0;
        break;
    case 128:
        AddInterest(0, 30000);
        result = 0;
        break;
    case 129:
        AddAbility(0, 50000);
        result = 0;
        break;
    case 130:
        AddInterest(3, 15000);
        result = 0;
        break;
    case 131:
        AddInterest(3, 50000);
        result = 0;
        break;
    case 132:
        AddInterest(3, 90000);
        result = 0;
        break;
    case 133:
        AddInterest(4, 50000);
        AddInterest(5, 50000);
        result = 0;
        break;
    case 134:
        AddAbility(4, 50000);
        AddInterest(5, 90000);
        result = 0;
        break;
    case 135:
        AddAbility(4, 90000);
        AddInterest(5, 50000);
        result = 0;
        break;
    case 136:
        AddInterest(4, 90000);
        AddInterest(5, 90000);
        result = 0;
        break;
    case 137:
        AddInterest(4, 30000);
        result = 0;
        break;
    case 138:
        AddInterest(4, 90000);
        result = 0;
        break;
    case 139:
        AddAbility(5, 90000);
        AddInterest(4, 50000);
        result = 0;
        break;
    case 140:
        AddInterest(5, 30000);
        result = 0;
        break;
    case 141:
        AdjustFriendship(1);
        result = 0;
        break;
    case 142:
        AdjustFriendship(-1);
        result = 0;
        break;
    case 2:
        AdjustFriendship(1);
        result = 0;
        break;
    case 3:
        AdjustFriendship(2);
        result = 0;
        break;
    case 4:
        AdjustFriendship(3);
        result = 0;
        break;
    case 5:
        AdjustFriendship(4);
        result = 0;
        break;
    case 6:
        AdjustFriendship(5);
        result = 0;
        break;
    case 7:
        AdjustFriendship(-1);
        result = 0;
        break;
    case 8:
        AdjustFriendship(-2);
        result = 0;
        break;
    case 9:
        AdjustFriendship(-3);
        result = 0;
        break;
    case 10:
        AdjustFriendship(-4);
        result = 0;
        break;
    case 11:
        AdjustFriendship(-5);
        result = 0;
        break;
    case 0:
    case 1:
    default:
        result = 0;
        break;
    }
    return result;
}
