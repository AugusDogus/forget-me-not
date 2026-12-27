#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Item.h"

struct ItemStorage {
    u8 unknown[0x27E4C];
    s16 quantity[4];
};

extern "C" {
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
s32 GetBaseToolId(s32);
void DecrementWateringCanCharge(void*, s32);
void SetChildInfluenceFromItem(void*, s32);
void AwardToolGroupPoints(void*, s32);
void IncrementToolUseCount(void*, s32);
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
void SetPlayerActionSkillGroup(void*, s32, s32);
f32 GetPlayerActionSpeedScale(void*, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
void SetActorDisplayHeldItem(s32, s32);
void* SetAnimationEventTrack(void*, u32);
s32 GetAnimationEventTrack(s32);
extern ItemStorage* gSaveGame;
}

static inline s32 HeldItem(void* self) {
    return Field<s32>(Field<void*>(self, 0x135C), 0x144);
}

static inline void BeginItemAction(u8* self, s32 action, s32 motion, s32 enabled, s32 firstItem) {
    AwardPlayerActionSkillPoints(Field<void*>(self, 0x135C), action, firstItem, Field<s32>(self, 0x138C), enabled);
    AwardToolGroupPoints(Field<void*>(self, 0x135C), HeldItem(self));
    IncrementToolUseCount(Field<void*>(self, 0x135C), HeldItem(self));
    SetPlayerActionSkillGroup(Field<void*>(self, 0x135C), action, HeldItem(self));
    f32 frame = GetPlayerActionSpeedScale(Field<void*>(self, 0x135C), action, HeldItem(self));
    SetChildInfluenceFromItem(self, HeldItem(self));
    s32 id = HeldItem(self);
    const ItemInfo* item = itemTable;
    item += id;
    SetItemDisplayModel(&item, reinterpret_cast<GplInstance**>(self + 0x1458));
    Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
    SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1458));
    PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), motion, Field<s32>(self, 0x138C), HeldItem(self), 0, 4,
                frame);
}

extern "C" {
void BeginPlayerItemUse(u8* self) {
    s32 firstItem = HeldItem(self);
    s32 enabled = 1;
    if (int(itemTable[firstItem].category) == 6 && Field<int>(self, 0x138C) == 7 &&
        Field<s32>(self, 0x1390) == 0x49) {
        enabled = 0;
    }
    BeginItemAction(self, 0xF, 0x39, enabled, firstItem);
    s32 item = HeldItem(self);
    if (int(itemTable[item].category) == 3) {
        s32 index = GetBaseToolId(item) - 0x4EC;
        if (s16(gSaveGame->quantity[index]) <= 0) {
            SetAnimationEventTrack(self + 0xC4, GetAnimationEventTrack(20));
        }
    }
    DecrementWateringCanCharge(self, HeldItem(self));
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerWateringCanRefill(u8* self) {
    BeginItemAction(self, 0x26, 0x3A, 1, HeldItem(self));
}
}
