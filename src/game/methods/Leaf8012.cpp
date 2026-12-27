#include "game/ShadowCamera.h"
#include "game/Field.h"
#include "game/SaveGame.h"

extern "C" {

extern u32 lbl_80349354;
extern bool shadowManagerInitialized;

void OnChildDialogueTopicSelected() {}

void StorePurchaseMessageResult(u32 value) { lbl_80349354 = value; }

}

const StatusLevel* PlayerStatus::RanchingSkill() const { return &ranchingSkill; }

const StatusLevel* PlayerStatus::FarmingSkill() const { return &farmingSkill; }

const StatusLevel* PlayerStatus::CookingSkill() const { return &cookingSkill; }

extern "C" {
u8 GetPlayerSkillRank(const StatusLevel* self) { return self->level; }

u8 HasResidentStatTopic(const ResidentRecord* self) { return self->statTopic; }

s16 GetResidentGiftItem(const ResidentRecord* self) { return self->previousItem; }

u8 GetResidentAffinity(const ResidentRecord* self) { return self->mood; }

u8 GetDialogueItemTrait2(const void* self) { return Field<u8>(Field<void*>(self, 0), 0x14); }

u8 GetDialogueItemTrait1(const void* self) { return Field<u8>(Field<void*>(self, 0), 0x13); }

u8 GetFirstDialogueItemTrait(const void* self) { return Field<u8>(Field<void*>(self, 0), 0x12); }

u8 GetDialogueItemCategory(const void* self) { return Field<u8>(Field<void*>(self, 0), 0); }

ChildStats* GetChildStats(void* self) { return &static_cast<SaveGame*>(self)->childStats; }

u32 GetSavedCatId(const SaveGame* self) { return self->catId; }

u32 GetSavedDogId(const SaveGame* self) { return self->dogId; }

void SetPendingOffer(void* self, u8 value) { Field<u8>(self, 0x575) = value; }

u8 HasPendingOffer(const void* self) { return Field<u8>(self, 0x575); }

void OnSoundManagerShutdown() {}

bool IsShadowManagerInitialized() { return shadowManagerInitialized; }

const ShadowExtents* GetShadowExtents() { return &ShadowPasses::extents; }

MtxPtr GetShadowLightViewMatrix() { return ShadowPasses::lightView; }

MtxPtr GetShadowRotationMatrix() { return ShadowPasses::rotation; }

u8* GetWaypointPathPosition(u8* self) { return self + 0x10; }

f32 GetWaypointPathSpeed(const void* self) { return Field<f32>(self, 0xC); }

u32 GetCurrentWaypointIndex(const void* self) { return Field<u32>(Field<void*>(self, 0x1C), 8); }

void IgnoreStraightCursorSnap() {}

} // extern "C"
