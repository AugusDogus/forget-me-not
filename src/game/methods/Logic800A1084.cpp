#include "game/CropGraphic.h"
#include "game/CropModels.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Texture.h"
#include "game/GameTime.h"
#ifdef AWL_HOST
#include "game/RideAnimal.h"
#include "sdk/grass.h"
#endif

extern "C" s32 GetCropHandlerIndex(const CropItem* crop) {
    switch (crop->Kind()) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return 4;
    }
}

extern "C" {
extern const u16 lbl_80250038[6];

void SetTreeBSeason(CropGraphic* self, s32 index) {
    u16 texture = lbl_80250038[index];
    TexturePalette* palette = self->models->treeModels.treePalettes[1];
    self->object->SetTexture(1, palette->Entry(texture));
    self->season = index;
}

extern CropHandlers lbl_802B27F0[5];

void SelectCropGraphicHandlers(CropGraphic* self, const CropItem& crop) {
    if (self->crop != crop) {
        self->crop = crop;
        s32 index = GetCropHandlerIndex(&crop);
        self->handlers = &lbl_802B27F0[index];
    }
}

extern const s8 lbl_80250044[40];

s32 GetTreeSeasonIndex(const GameTime* time) {
    u32 firstDay = time->Season() * 10;
    u32 day = time->Day();
    return lbl_80250044[(day + firstDay) % 40];
}

void* GetGrassPatchRecord(void*, s32);
u32 GetGrassGrowth(const void*);
u16 SetGrassGrowth(void*, u32);
s32 GetDailyGrassGrowth();
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

#ifdef AWL_HOST
void ApplyDailyGrassGrowth(FieldMarker* self, u32 flags) {
    if (flags & 0x10) {
        GrassRecord* record = self->Record();
        SetGrassGrowth(record, record->growth + GetDailyGrassGrowth());
    }
}
#else
void ApplyDailyGrassGrowth(const void* self, u32 flags) {
    if (flags & 0x10) {
        void* record = GetGrassPatchRecord(gSaveGame, Field<u16>(self, 0x72));
        s32 amount = GetDailyGrassGrowth();
        u32 current = GetGrassGrowth(record);
        SetGrassGrowth(record, current + amount);
    }
}
#endif
}

extern "C" s32 GetGrassGrowthStage(const void* self) {
#ifdef AWL_HOST
    u32 amount = static_cast<const GrassRecord*>(self)->growth;
#else
    u32 amount = Field<u16>(self, 4);
#endif
    if (amount < 150) {
        return 0;
    }
    if (amount < 300) {
        return 1;
    }
    s32 level = 3;
    if (amount < 450) {
        level = 2;
    }
    return level;
}

extern "C" {

void UpdateSavedHorseStateFlag(const void* self) {
    u8 enabled = 1;
#ifdef AWL_HOST
    switch (static_cast<const RideAnimal*>(self)->state) {
#else
    switch (Field<s32>(self, 0xD4)) {
#endif
    case 0:
    case 1:
    case 3:
    case 10:
    case 11:
    case 12:
    case 13:
        break;
    default:
        enabled = 0;
        break;
    }
#ifdef AWL_HOST
    gSaveGame->player.horseStateFlag = enabled;
#else
    Field<u8>(gSaveGame, 0x11CFC) = enabled;
#endif
}

#ifdef AWL_HOST
bool IsHorseBeingRidden(const RideAnimal*);
u8 ShouldPauseRidingForEvent(const RideAnimal* self) {
    return IsHorseBeingRidden(self) && !gEventManager->script.Idle();
}
#else
extern void* gEventManager;

u8 ShouldPauseRidingForEvent(const void* self) {
    s32 kind = Field<s32>(self, 0xD4);
    u8 matches;
    if (kind == 10 || static_cast<u32>(kind) - 11 <= 5 || kind == 17) {
        matches = 1;
    } else {
        matches = 0;
    }
    if (matches == 1) {
        void* state = gEventManager;
        u8 idle = 0;
        if (Field<s32>(state, 0x680) == -1 && Field<s32>(state, 0x58C) == 0) {
            idle = 1;
        }
        if (!idle) {
            return 1;
        }
    }
    return 0;
}
#endif
}
