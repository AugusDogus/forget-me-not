#include "game/DisplayObject.h"
#include "game/PlayerFields.h"
#include "game/Item.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
struct ItemStorage {
    u8 unknown[0x27E4C];
    s16 counts[4];
};
#endif

extern "C" {
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
s32 GetBaseToolId(s32);
void DecrementWateringCanCharge(void*, s32);
void SetChildInfluenceFromItem(void*, s32);
#ifdef AWL_HOST
void AwardToolGroupPoints(PlayerStatus*, s32);
void IncrementToolUseCount(PlayerStatus*, s32);
void SetPlayerActionSkillGroup(PlayerStatus*, s32, s32);
f32 GetPlayerActionSpeedScale(PlayerStatus*, s32, s32);
void PlayPlayerActionMotionAtSpeed(ResidentSlot*, s32, s32, s32, s32, s32, f32);
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
EventTrack* GetAnimationEventTrack(s32);
#else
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
#endif
}

static inline s32 HeldItem(void* self) {
#ifdef AWL_HOST
    return Player(self).status->item;
#else
    return Field<s32>(Field<void*>(self, 0x135C), 0x144);
#endif
}

static inline void BeginItemAction(u8* self, s32 action, s32 motion, s32 enabled, s32 firstItem) {
    AwardPlayerActionSkillPoints(PLAYER_FIELD(self, status, void*, 0x135C), action, firstItem,
                                 PLAYER_FIELD(self, targetId.kind, s32, 0x138C), enabled);
    AwardToolGroupPoints(PLAYER_FIELD(self, status, void*, 0x135C), HeldItem(self));
    IncrementToolUseCount(PLAYER_FIELD(self, status, void*, 0x135C), HeldItem(self));
    SetPlayerActionSkillGroup(PLAYER_FIELD(self, status, void*, 0x135C), action, HeldItem(self));
    f32 frame = GetPlayerActionSpeedScale(PLAYER_FIELD(self, status, void*, 0x135C), action, HeldItem(self));
    SetChildInfluenceFromItem(self, HeldItem(self));
    s32 id = HeldItem(self);
    const ItemInfo* item = itemTable;
    item += id;
#ifdef AWL_HOST
    PlayerActor& actor = Player(self);
    SetItemDisplayModel(&item, &actor.secondary);
    actor.display->playback.first = NULL;
    SetActorDisplayHeldItem(actor.display, actor.secondary);
#else
    SetItemDisplayModel(&item, reinterpret_cast<GplInstance**>(self + 0x1458));
    Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
    SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1458));
#endif
    PlayPlayerActionMotionAtSpeed(PLAYER_FIELD(self, display, s32, 0xBC), motion,
                                  PLAYER_FIELD(self, targetId.kind, s32, 0x138C), HeldItem(self), 0, 4, frame);
}

extern "C" {
void BeginPlayerItemUse(u8* self) {
    s32 firstItem = HeldItem(self);
    s32 enabled = 1;
    if (int(itemTable[firstItem].category) == 6 && PLAYER_FIELD(self, targetId.kind, int, 0x138C) == 7 &&
        PLAYER_FIELD(self, targetId.index, s32, 0x1390) == 0x49) {
        enabled = 0;
    }
    BeginItemAction(self, 0xF, 0x39, enabled, firstItem);
    s32 item = HeldItem(self);
    if (int(itemTable[item].category) == 3) {
        s32 index = GetBaseToolId(item) - 0x4EC;
        if (s16(gSaveGame->counts[index]) <= 0) {
#ifdef AWL_HOST
            SetAnimationEventTrack(&Player(self).motion, GetAnimationEventTrack(20));
#else
            SetAnimationEventTrack(self + 0xC4, GetAnimationEventTrack(20));
#endif
        }
    }
    DecrementWateringCanCharge(self, HeldItem(self));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerWateringCanRefill(u8* self) {
    BeginItemAction(self, 0x26, 0x3A, 1, HeldItem(self));
}
}
