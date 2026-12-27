#include "game/Field.h"
#include "game/Rucksack.h"
#include "game/FrameEvents.h"
#include "game/ScreenEffect.h"
#include "game/Item.h"
#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
#endif

extern "C" {
#ifdef AWL_HOST
s32 EnterHybridPlantState(Hybrid::Plant*, s32);
u8 IsHybridMessageWindowIdle();
extern const GXColor lbl_3_rodata_16D4;
extern const GXColor lbl_3_rodata_16D8;

s32 CollectHybridCrossingResult(Hybrid::Plant* self) {
    if (IsHybridMessageWindowIdle()) {
        Rucksack& bag = gSaveGame->rucksack;
        if (bag.CanChange(self->result.item, 1)) {
            bag.Change(self->result.item, 1);
        }
        EnterHybridPlantState(self, self->result.type == 0 ? 0x10 : 0x14);
    }
    return 0;
}

void PrepareHybridCropInspection(Hybrid::Plant* self) {
    gClock->running = false;
    self->result.Reset();
    s32 item = gSaveGame->player.item;
    if (item != NoItem) {
        self->result.first = item;
        gRuntimeState->field3C = item;
        EnterHybridPlantState(self, 0x16);
        return;
    }
    gScreenEffects->fade.Start(lbl_3_rodata_16D4, lbl_3_rodata_16D8, 1.0f, true, false);
}
#else
s32 EnterHybridPlantState(void*, s32);
u8 IsHybridMessageWindowIdle(void*);
extern void* gSaveGame;

s32 CollectHybridCrossingResult(void* self) {
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
    if (IsHybridMessageWindowIdle(self)) {
        if (bag.CanChange(Field<s32>(self, 0x14C), 1)) {
            bag.Change(Field<s32>(self, 0x14C), 1);
        }
        if (Field<s32>(self, 0x150) == 0) {
            EnterHybridPlantState(self, 0x10);
        } else {
            EnterHybridPlantState(self, 0x14);
        }
    }
    return 0;
}

void ClearTextBuffer(void*);
extern const GXColor lbl_3_rodata_16D4;
extern const GXColor lbl_3_rodata_16D8;
extern void* gRuntimeState;

void PrepareHybridCropInspection(u8* self) {
    gClock->running = false;
    ClearTextBuffer(self + 0x138);
    Field<s32>(self, 0x14C) = 0;
    Field<s32>(self, 0x148) = 0;
    Field<s32>(self, 0x144) = 0;
    Field<s32>(self, 0x150) = 6;
    Field<s16>(self, 0x158) = 0;
    Field<u8>(self, 0x15A) = 0;
    Field<u8>(self, 0x15B) = 0;

    s32 item = Field<s32>(gSaveGame, 0x11CC4);
    if (item != 0) {
        Field<s32>(self, 0x144) = item;
        Field<s32>(gRuntimeState, 0x3C) = item;
        EnterHybridPlantState(self, 0x16);
        return;
    }
    gScreenEffects->fade.Start(lbl_3_rodata_16D4, lbl_3_rodata_16D8, 1.0f, true, false);
}
#endif

bool IsHybridCropItem(s32 item) {
    s32 category = itemTable[item].category;
    return category == Produce || category == Seed;
}

bool IsHybridCrossingItem(s32 item) {
    s32 category = itemTable[item].category;
    return IsHybridCropItem(item) || category == 10;
}
}

extern "C" bool MatchesHybridSpecies28(u16 first, u16 second) {
    s32 flags = first | second;
    bool matches = false;
    if ((flags & 0x1140) == 0x1140 && (flags & 0x880)) {
        matches = true;
    }
    return matches;
}

extern "C" bool MatchesHybridSpecies29(u16 first, u16 second) {
    s32 flags = first | second;
    bool matches = false;
    if ((flags & 0x540) == 0x540 && (flags & 0x880)) {
        matches = true;
    }
    return matches;
}
