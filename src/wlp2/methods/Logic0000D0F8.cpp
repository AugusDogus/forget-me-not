#include "game/CropItem.h"
#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/Item.h"
#include "game/FrameEvents.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
#endif

extern "C" {
#ifdef AWL_HOST
s16 GetCropSpecies(const CropItem*);
#else
s32 GetCropSpecies(const CropItem*);
extern void* gRuntimeState;
extern void* gSaveGame;
#endif
extern SceneController* gSceneController;
}

#ifndef AWL_HOST
static inline void CopyVector(Vec& dst, const Vec& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

static inline void SetRoomPosition(const Vec& position) {
    void* data = gSaveGame;
    Field<s32>(data, 0x2A290) = 13;
    CopyVector(Field<Vec>(data, 0x29C78), position);
}

static inline void SetRoomHeading(const Vec& heading) {
    void* data = gSaveGame;
    Field<f32>(data, 0x29F84) = heading.x;
    Field<f32>(data, 0x29F88) = heading.y;
    Field<f32>(data, 0x29F8C) = heading.z;
}
#endif

#ifdef AWL_HOST
extern "C" s32 RequestHybridCropNaming(const Hybrid::Plant* self) {
#else
extern "C" s32 RequestHybridCropNaming(const void* self) {
#endif
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
#ifdef AWL_HOST
    Hybrid::SetReturnPosition();
    CropItem crop(self->result.item);
#else
    Vec position = {-2.4f, 0.0f, -4.5f};
    SetRoomPosition(position);
    Vec heading = {0.0f, 0.0f, -1.0f};
    SetRoomHeading(heading);

    // State 16 is entered only for a newly discovered generation-2 crop.
    // These species cover every generation-2 entry in cropTable.
    CropItem crop(Field<s32>(self, 0x14C));
#endif
    s32 nameSlot;
    switch (GetCropSpecies(&crop)) {
    case 19:
        nameSlot = 4;
        break;
    case 20:
        nameSlot = 5;
        break;
    case 21:
        nameSlot = 6;
        break;
    case 22:
        nameSlot = 7;
        break;
    case 23:
        nameSlot = 8;
        break;
    case 50:
        nameSlot = 9;
        break;
    case 51:
        nameSlot = 10;
        break;
    case 52:
        nameSlot = 11;
        break;
    case 53:
        nameSlot = 12;
        break;
    case 24:
        nameSlot = 13;
        break;
    case 25:
        nameSlot = 14;
        break;
    case 26:
        nameSlot = 15;
        break;
    case 27:
        nameSlot = 16;
        break;
    case 54:
        nameSlot = 17;
        break;
    case 55:
        nameSlot = 18;
        break;
    case 56:
        nameSlot = 19;
        break;
    case 57:
        nameSlot = 20;
        break;
    case 28:
        nameSlot = 21;
        break;
    case 29:
        nameSlot = 22;
        break;
    case 30:
        nameSlot = 23;
        break;
    case 31:
        nameSlot = 24;
        break;
    case 58:
        nameSlot = 25;
        break;
    case 59:
        nameSlot = 26;
        break;
    case 60:
        nameSlot = 27;
        break;
    case 76:
        nameSlot = 28;
        break;
    case 77:
        nameSlot = 29;
        break;
    case 78:
        nameSlot = 30;
        break;
    case 79:
        nameSlot = 31;
        break;
    case 80:
        nameSlot = 32;
        break;
    case 81:
        nameSlot = 33;
        break;
    case 82:
        nameSlot = 34;
        break;
    case 83:
        nameSlot = 35;
        break;
    case 84:
        nameSlot = 36;
        break;
    }
#ifdef AWL_HOST
    gRuntimeState->field20 = 0;
    gRuntimeState->field1C = nameSlot;
#else
    Field<s32>(gRuntimeState, 0x20) = 0;
    Field<s32>(gRuntimeState, 0x1C) = nameSlot;
#endif
    gSceneController->Request(0x28, false);
    return 0;
}

extern "C" {
#ifdef AWL_HOST
bool TryStartEventById(EventManager*, s32, s32, s32);

void StartHybridInspectionItemReturn(Hybrid::Plant* self) {
    gClock->running = false;
    self->step = 0;
    s32 item = gSaveGame->player.item;
#else
s32 TryStartEventById(void*, s32, s32, s32);
extern void* gEventManager;

void StartHybridInspectionItemReturn(void* self) {
    gClock->running = false;
    Field<s32>(self, 0xE0) = 0;
    void* data = gSaveGame;
    s32 item = Field<s32>(data, 0x11CC4);
#endif
    TryStartEventById(gEventManager, 0x190, item != NoItem ? 2 : 0, 0);
}
}

struct HybridTraits {
    HybridTraits() : species(0), quality(0), allSeasons(false), allSoils(false) {}

    s32 species;
    s32 quality;
    bool allSeasons;
    bool allSoils;
};

extern "C" {
s32 ResolveDominantHybridParent(void*, s32, s32, s32, const HybridTraits&);
s32 ResolveHybridParentTraits(void*, s32, s32, s32, const HybridTraits&);
}

static inline bool IsCrop(s32 category) {
    return category == Produce || category == Seed;
}

static inline bool CanCross(s32 item) {
    s32 category = itemTable[item].category;
    return IsCrop(category) || category == 10;
}

extern "C" s32 ValidateAndCrossHybridItems(void* self, s32 first, s32 second, s32 mode) {
    if (!CanCross(first)) {
        return 1;
    }
    if (!CanCross(second)) {
        return 2;
    }
    HybridTraits traits;
    return ResolveHybridParentTraits(self, first, second, mode, traits);
}

static inline void ApplyFlower(HybridTraits& traits, const CropItem& crop, s32 flower) {
    traits.species = GetCropSpecies(&crop);
    traits.quality = flower == 0x441 ? 2 : crop.Quality();
    traits.allSeasons = flower == 0x43F || crop.AllSeasons();
    traits.allSoils = flower == 0x440 || crop.AllSoils();
}

extern "C" s32 ResolveHybridParentTraits(void* self, s32 first, s32 second, s32 mode, const HybridTraits& input) {
    HybridTraits traits = input;
    bool firstFlower = itemTable[first].category == 10;
    bool secondFlower = itemTable[second].category == 10;
    if (firstFlower && secondFlower) {
        return 3;
    }
    if (firstFlower) {
        CropItem crop(second);
        s32 kind = crop.Kind();
        if (kind != 2 && kind != 3) {
            ApplyFlower(traits, crop, first);
        } else {
            return 4;
        }
    } else if (secondFlower) {
        CropItem crop(first);
        s32 kind = crop.Kind();
        if (kind != 2 && kind != 3) {
            ApplyFlower(traits, crop, second);
        } else {
            return 4;
        }
    } else {
        CropItem a(first);
        CropItem b(second);
        if (GetCropSpecies(&a) == GetCropSpecies(&b)) {
            traits.species = GetCropSpecies(&a);
            traits.quality = a.Quality() > b.Quality() ? a.Quality() : b.Quality();
            traits.allSeasons = a.AllSeasons() || b.AllSeasons();
            traits.allSoils = a.AllSoils() || b.AllSoils();
        }
    }
    return ResolveDominantHybridParent(self, first, second, mode, traits);
}
