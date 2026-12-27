#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Motion.h"

struct ActionState;

extern "C" {
s32 GetChapterMotionBank(s32 actor) {
    return motionActionTables.chapters[actor][gClock->Chapter()];
}

s32 GetPlayerToolMotionColumn(ActionState*, s32 actor, s32, s32 target) {
    if (target != 0) {
        return 0xA;
    }
    switch (actor) {
    case 17:
    default:
        return 0;
    case 14:
        return 6;
    case 1:
        return 2;
    case 2:
        return 0;
    case 3:
        return 1;
    case 4:
        return 3;
    case 5:
    case 6:
        return 6;
    case 7:
        return 4;
    case 8:
        return 5;
    case 9:
    case 10:
        return 7;
    case 11:
        return 8;
    case 12:
        return 9;
    }
}

s32 GetResidentMotionBank(s32 actor, s32 slot) {
    if (slot < 0) {
        slot = 0;
    }
    if (actor < 1 || actor > 36) {
        actor = 0;
    }
    return residentMotionSlots.banks[actor][slot];
}

s32 ResolveResidentMotionBank(ActionState*, s32 actor, s32 variant) {
    switch (variant) {
    case 0:
    case 1:
        return 43;
    case 2:
    case 3:
        return 38;
    case 4:
    case 5:
        return 49;
    case 6:
        return 9;
    case 7:
        return 12;
    case 8:
        return 28;
    case 9:
        return 29;
    case 10:
        return 34;
    case 11:
        return 41;
    case 12:
        return 50;
    case 13:
    case 14:
    case 15:
        return 4;
    case 16:
    case 17:
    case 18:
        return 5;
    case 19:
    case 20:
    case 21:
        return 6;
    default:
        return motionActionTables.chapters[actor][gClock->Chapter()];
    }
}
}

#include "game/CharacterArchive.h"
#include "game/ResidentSlot.h"
#ifdef AWL_HOST
#include <new>
#endif

struct MotionOptions {
#ifdef AWL_HOST
    MotionOptions() : kind(0) { parameters[0] = 0; }
    explicit MotionOptions(s32 variant) : kind(2) { parameters[0] = variant; }
    virtual ~MotionOptions() {}
#else
    virtual ~MotionOptions();
#endif
    s32 kind;
    s32 parameters[2];
};

enum AnimalModelSlot {
    Cow0Slot, Cow1Slot, Cow2Slot, HorseSlot, Sheep1Slot, Sheep2Slot, CatSlot, Goat1Slot, Goat2Slot
};

static inline void SetLivestockModel(ResidentResources* self, const ArchiveSlot34& source) {
    self->skeleton = source.skeleton;
    self->geometry = source.geometry;
    self->animation = source.animation;
}

extern "C" {
void __destroy_arr(void*, void (*)(void*, s32), s32, s32);
void ApplyLivestockPalettes(ResidentResources*, s32);
void DestroyPaletteArchiveSlot(void*, s32);
void DestroyAnimalModelArchiveSlot(void*, s32);
void DestroyCharacterArchiveSlot(void*, s32);
void* CreateActorModel(ActorModel**, Skeleton*, GplResource*, void*);
void* CreateSkinnedActorModel(ActorModel**, Skeleton*, GplResource*, void*);
void SetActorModelTexture(ActorModel*, u32, TextureEntry*);
void BindGplTexturePalette(GplResource*, TexturePalette*);
TextureEntry* GetTexturePaletteEntry(TexturePalette*, u32);
extern const s32 lbl_8029EA6C[];
extern ArchiveSlot44 lbl_802EC910[5];
extern ArchiveSlot44 wildAnimalModels[5];
extern ArchiveSlot34 animalModelSlots[11];
#ifdef AWL_HOST
void LoadGoatModel(s32);
#endif
extern ArchiveSlot44 lbl_802ECE3C[22];
extern ArchiveSlot30 lbl_802ED454[9];
extern ArchiveSlot30 dogPaletteArchives[2];
extern ArchiveSlot fishModelResources;

MotionOptions* ConstructMotionOptions(MotionOptions* options) {
#ifdef AWL_HOST
    return new (options) MotionOptions;
#else
    Field<const s32*>(options, 0) = lbl_8029EA6C;
    options->kind = 0;
    options->parameters[0] = 0;
    return options;
#endif
}

MotionOptions* ConstructVariantMotionOptions(MotionOptions* options, s32 variant) {
#ifdef AWL_HOST
    return new (options) MotionOptions(variant);
#else
    Field<const s32*>(options, 0) = lbl_8029EA6C;
    options->kind = 2;
    options->parameters[0] = variant;
    return options;
#endif
}

AnimationBank* GetFishAnimationBank() {
    return fishModelResources.animations;
}

void CreateFishModel(ResidentResources* self) {
    self->skeleton = fishModelResources.skeleton;
    self->geometry = fishModelResources.geometry;
    self->base = fishModelResources.palette;
    CreateActorModel(&self->model, self->skeleton, self->geometry, NULL);
    BindGplTexturePalette(self->model->geometry, self->base);
#ifdef AWL_HOST
    self->object = NULL;
#else
    Field<u32>(self, 0x24) = 0;
#endif
}

void DestroyDogPaletteSlots() {
    __destroy_arr(dogPaletteArchives, &DestroyPaletteArchiveSlot, sizeof(ArchiveSlot30), 2);
}

void DestroyLivestockPaletteSlots() {
    __destroy_arr(lbl_802ED454, &DestroyPaletteArchiveSlot, sizeof(ArchiveSlot30), 9);
}

void DestroyAlternateCharacterModelSlots() {
    __destroy_arr(lbl_802ECE3C, &DestroyCharacterArchiveSlot, sizeof(ArchiveSlot44), 22);
}

void DestroyAnimalModelSlots() {
    __destroy_arr(animalModelSlots, &DestroyAnimalModelArchiveSlot, sizeof(ArchiveSlot34), 11);
}

void DestroyWildAnimalModelSlots() {
    __destroy_arr(wildAnimalModels, &DestroyCharacterArchiveSlot, sizeof(ArchiveSlot44), 5);
}

void DestroyPoultryModelSlots() {
    __destroy_arr(lbl_802EC910, &DestroyCharacterArchiveSlot, sizeof(ArchiveSlot44), 5);
}

void CreateLivestockModel(ResidentResources* self, s32 slot, s32 kind, s32 appearance,
                          void* storage) {
    const s32 sheepKind = 24;
    const s32 woolReady = 2;
    switch (kind) {
    case 0:
    case 2:
        SetLivestockModel(self, animalModelSlots[Cow1Slot]);
        break;
    case 1:
    case 3:
        SetLivestockModel(self, animalModelSlots[Cow2Slot]);
        break;
    case 4:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 5:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 6:
    case 8:
        SetLivestockModel(self, animalModelSlots[Cow1Slot]);
        break;
    case 7:
    case 9:
        SetLivestockModel(self, animalModelSlots[Cow2Slot]);
        break;
    case 10:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 11:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 12:
    case 14:
        SetLivestockModel(self, animalModelSlots[Cow1Slot]);
        break;
    case 13:
    case 15:
        SetLivestockModel(self, animalModelSlots[Cow2Slot]);
        break;
    case 16:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 17:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 18:
    case 20:
        SetLivestockModel(self, animalModelSlots[Cow1Slot]);
        break;
    case 19:
    case 21:
        SetLivestockModel(self, animalModelSlots[Cow2Slot]);
        break;
    case 22:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case 23:
        SetLivestockModel(self, animalModelSlots[Cow0Slot]);
        break;
    case sheepKind:
        if (appearance != woolReady) {
            SetLivestockModel(self, animalModelSlots[Sheep2Slot]);
        } else {
            SetLivestockModel(self, animalModelSlots[Sheep1Slot]);
        }
        break;
    case 25:
#ifdef AWL_HOST
        // Startup preloads only the female goat. Saved kind 25 uses the other archive.
        if (!animalModelSlots[Goat1Slot].skeleton) {
            LoadGoatModel(kind);
        }
#endif
        SetLivestockModel(self, animalModelSlots[Goat1Slot]);
        break;
    case 26:
        SetLivestockModel(self, animalModelSlots[Goat2Slot]);
        break;
    case 27:
        SetLivestockModel(self, animalModelSlots[HorseSlot]);
        break;
    }
    CreateSkinnedActorModel(&self->model, self->skeleton, self->geometry, storage);
#ifdef AWL_HOST
    self->object = NULL;
#else
    switch (kind) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
    case 10:
    case 11:
    case 12:
    case 13:
    case 16:
    case 17:
    case 18:
    case 19:
    case 22:
    case 23:
        Field<u32>(self, 0x24) = 0;
        break;
    case 2:
    case 3:
    case 8:
    case 9:
    case 14:
    case 15:
    case 20:
    case 21:
        Field<u32>(self, 0x24) = 0;
        break;
    case 25:
    case 26:
        Field<u32>(self, 0x24) = 0;
        break;
    default:
        Field<u32>(self, 0x24) = 0;
        break;
    }
#endif
    ApplyLivestockPalettes(self, slot);
}

void ApplyLivestockPalettes(ResidentResources* self, s32 slot) {
    const ArchiveSlot30& palettes = lbl_802ED454[slot];
    self->base = palettes.first;
    self->eyes = palettes.second;
    SetActorModelTexture(self->model, 2, GetTexturePaletteEntry(self->base, 0));
    SetActorModelTexture(self->model, 0, GetTexturePaletteEntry(self->eyes, 0));
}
}
