#include "game/Field.h"

extern "C" {

extern u8 motionSlots[];
extern u32 maxAnimalModelBytes;
extern u32 maxPoultryModelBytes;
extern u32 lbl_803490E8;
extern u32 lbl_803490EC;

void SetRoomChangeTree(void* self, u32 value) { Field<u32>(self, 0) = value; }

void ClearRoomChangeTree(void* self) { Field<u32>(self, 0) = 0; }

u8* GetMotionSlots() { return motionSlots; }

s32 GetDefaultOwlMotionAction() { return 0; }

s32 GetDefaultDarActorMotionAction() { return 0; }

u32 GetMaxAnimalModelBytes() { return maxAnimalModelBytes; }

u32 GetMaxPoultryModelBytes() { return maxPoultryModelBytes; }

u32 GetCatModelBytes() { return lbl_803490E8; }

s32 GetDogModelBufferBytes() { return 0x41E0; }

u32 GetModelBufferOverhead() { return lbl_803490EC; }

} // extern "C"
