#include "game/Field.h"
#include "game/FaceAnimation.h"
#ifdef AWL_HOST
#include "game/CharacterArchive.h"
#include "game/ResidentSlots.h"
#endif

struct ActorModel;
struct TextureEntry;
struct TexturePalette;

namespace {
#ifdef AWL_HOST
typedef IndexTrack TextureAnimation;
typedef ResidentFace CharacterFace;
typedef ResidentExpressions CatFace;
#else
struct TextureAnimation {
    u8 data[0x10];
};

struct CharacterFace {
    AnimationPair current;
    s32 expression;
    void* animation;
    s32 character;
    TextureAnimation eyes;
    TextureAnimation mouth;
    u8 speaking;
};

struct CatFace {
    s32 frame;
    const AnimationPair* textures;
    s32 character;
    TextureAnimation eyes;
    TextureAnimation mouth;
};
#endif

}

extern "C" {
void* SetIndexTrackTime(TextureAnimation*, f32);
s32 SampleIndexTrack(TextureAnimation*);
void CloseResourceArchive(void*);
void SetActorModelTexture(ActorModel*, u32, TextureEntry*);
TextureEntry* GetTexturePaletteEntry(TexturePalette*, u32);
#ifdef AWL_HOST
extern ArchiveSlot30 dogPaletteArchives[2];
#else
extern u8 dogPaletteArchives[];
#endif

void ReleaseAllDogPalettes() {
#ifdef AWL_HOST
    for (s32 i = 0; i < 2; ++i) {
        dogPaletteArchives[i].archive.Close();
        dogPaletteArchives[i].first = NULL;
        dogPaletteArchives[i].second = NULL;
    }
#else
    CloseResourceArchive(dogPaletteArchives);
    Field<TexturePalette*>(dogPaletteArchives, 0x28) = NULL;
    Field<TexturePalette*>(dogPaletteArchives, 0x2C) = NULL;
    CloseResourceArchive(dogPaletteArchives + 0x30);
    Field<TexturePalette*>(dogPaletteArchives, 0x58) = NULL;
    Field<TexturePalette*>(dogPaletteArchives, 0x5C) = NULL;
#endif
}

void SetFaceSpeakingState(CharacterFace* self, u8 speaking) {
    if ((self->speaking ^ speaking) != 0) {
        if (self->current.second >= 0x3A) {
            SetIndexTrackTime(&self->mouth, 0.0f);
        }
    }
    self->speaking = speaking;
}

void ApplyCatFaceTextures(CatFace* self, ActorModel* model, TexturePalette* eyes, TexturePalette* mouth) {
    const AnimationPair& pair = self->textures[self->frame];
    s32 eyeTexture = pair.first;
    s32 mouthTexture = pair.second;
    if (eyeTexture >= 20) {
        eyeTexture = SampleIndexTrack(&self->eyes);
    }
    if (mouthTexture >= 20) {
        mouthTexture = SampleIndexTrack(&self->mouth);
    }
    SetActorModelTexture(model, 0, GetTexturePaletteEntry(eyes, eyeTexture));
    SetActorModelTexture(model, 1, GetTexturePaletteEntry(mouth, mouthTexture));
}
}
