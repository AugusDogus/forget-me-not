#include "dolphin/types.h"
#include "game/CharacterArchive.h"
#include "game/LoadQueue.h"
#include "game/FrameEvents.h"

struct CharacterInfo {
    const char* path;
    f32 parameters[4];
    u8 flag;
};

static inline void CacheCharacter(const char* name, const char* source) {
    FileManager* files = FileManager::Instance();
    LoadQueue* queue = LoadQueue::Instance();
    if (source == NULL) {
        source = name;
    }
    if (files->Locate(name) == FileManager::Aram) {
        queue->Reset();
        queue->Cache(name, source);
        queue->Wait();
    }
}

static inline bool IsChildVariant(s32 variant) {
    switch (variant) {
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
        return true;
    default:
        return false;
    }
}

extern "C" {
FrameArchive* RelocateFrameArchive(void*);
extern ArchiveSlot44 lbl_802ECE3C[22];
extern ArchiveSlot44 wildAnimalModels[5];
extern const CharacterInfo lbl_8024A2AC[];
extern const CharacterInfo lbl_8024A534[];
extern const char childBedModelCacheKey[];
extern const char wildAnimalModelCacheKey[];

void LoadAlternateCharacterModel(void*, s32 variant) {
    ArchiveSlot44* model = &lbl_802ECE3C[variant];
    const CharacterInfo* info = &lbl_8024A2AC[variant];
    if (IsChildVariant(variant)) {
        CacheCharacter(childBedModelCacheKey, info->path);
    } else {
        CacheCharacter(info->path, NULL);
    }
    model->archive.Load(info->path);
    model->skeleton = UnpackSkeleton(model->archive.At(1));
    OpenGpl(&model->geometry, static_cast<GeoPalette*>(model->archive.At(2)),
            static_cast<Skin*>(model->archive.At(3)));
    model->base = static_cast<TexturePalette*>(model->archive.At(4))->Unpack();
}

void ReleaseAlternateCharacterModels() {
    ArchiveSlot44* model;
    for (u32 i = 0; i < 22; ++i) {
        model = &lbl_802ECE3C[i];
        model->skeleton = NULL;
        CloseGpl(&model->geometry);
        model->geometry = NULL;
        model->base = NULL;
        model->eyes = NULL;
        model->mouth = NULL;
        model->extra = NULL;
        model->animation = NULL;
        model->archive.Close();
    }
}

void LoadWildAnimalModel(s32 character) {
    s32 index;
    switch (character) {
    default:
        return;
    case 0x2C:
        index = 0;
        break;
    case 0x2D:
        index = 1;
        break;
    case 0x2E:
        index = 2;
        break;
    case 0x2F:
        index = 4;
        break;
    case 0x30:
        index = 3;
        break;
    }
    const CharacterInfo* info = &lbl_8024A534[index];
    ArchiveSlot44* model = &wildAnimalModels[index];
    CacheCharacter(wildAnimalModelCacheKey, info->path);
    model->archive.Load(info->path);
    model->skeleton = UnpackSkeleton(model->archive.At(1));
    OpenGpl(&model->geometry, static_cast<GeoPalette*>(model->archive.At(2)),
            static_cast<Skin*>(model->archive.At(3)));
    model->base = static_cast<TexturePalette*>(model->archive.At(4))->Unpack();
    model->eyes = static_cast<TexturePalette*>(model->archive.At(5))->Unpack();
    if (model->archive.Size(7) != 0) {
        model->animation = RelocateFrameArchive(model->archive.At(7));
    } else {
        model->animation = NULL;
    }
}

extern u8 lbl_802ED604[9];

void QueueLivestockPalette(s32 slot, s32 variant, u8 alternate, s32 kind, u8 extra) {
    switch (variant) {
    case 0:
    case 2:
        variant = 0xC;
        break;
    case 1:
    case 3:
        variant = 0x18;
        break;
    case 4:
        variant = 4;
        break;
    case 5:
        variant = 5;
        break;
    case 6:
    case 8:
        variant = 0xA;
        break;
    case 7:
    case 9:
        variant = 0x14;
        break;
    case 10:
        variant = 2;
        break;
    case 11:
        variant = 3;
        break;
    case 12:
    case 14:
        variant = 0xE;
        break;
    case 13:
    case 15:
        variant = 0x1C;
        break;
    case 16:
        variant = 6;
        break;
    case 17:
        variant = 7;
        break;
    case 18:
    case 20:
        variant = 8;
        break;
    case 19:
    case 21:
        variant = 0x10;
        break;
    case 22:
        variant = 0;
        break;
    case 23:
        variant = 1;
        break;
    case 24:
        switch (kind) {
        default:
        case 0:
            variant = 0x22;
            break;
        case 1:
            variant = 0x24;
            break;
        case 2:
            variant = 0x20;
            break;
        }
        break;
    case 25:
        variant = 0x26;
        break;
    case 26:
        variant = 0x28;
        break;
    case 27:
        if (gClock->Chapter() == 5U) {
            variant = 0x2C;
        } else {
            variant = 0x2A;
        }
        break;
    }
    s32 offset = 0;
    if (extra && (variant == 0x10 || variant == 0x14 || variant == 0x18 || variant == 0x1C)) {
        offset = 2;
    }
    if (alternate) {
        ++offset;
    }
    lbl_802ED604[slot] = variant + offset;
}
}
