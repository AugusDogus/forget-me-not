#include "game/ActorModel.h"
#include "game/Texture.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef ResidentExpression TextureSequence;
typedef ResidentExpressions PairedTextures;
typedef AnimationPair TexturePair;
#else
struct TextureAnimation {
    u8 data[0x10];
};

struct TextureSequence {
    s32 frame;
    const s32* textures;
    TextureAnimation animation;
};

struct TexturePair {
    s32 first;
    s32 second;
};

struct PairedTextures {
    s32 frame;
    const TexturePair* textures;
    s32 character;
    TextureAnimation first;
    TextureAnimation second;
};
#endif

extern "C" {
#ifdef AWL_HOST
void TickIndexTrack(IndexTrack*);
s32 SampleIndexTrack(IndexTrack*);
u32 StartIndexTrack(IndexTrack*, FrameArchive*, u32, u32);
extern FrameArchive* animalEyes;
extern FrameArchive* animalMouth;
#else
void TickIndexTrack(void*);
s32 SampleIndexTrack(void*);
s32 StartIndexTrack(void*, s32, s32, s32);
extern s32 animalEyes;
extern s32 animalMouth;
#endif
extern const s32* lbl_8029FC8C[];
extern const TexturePair* lbl_8029FCB4[];

void SetPetOrWildAnimalEyeExpression(TextureSequence* self, s32 character, s32 frame) {
    if (frame != 11) {
        self->frame = frame;
        self->textures = lbl_8029FC8C[character - 0x27];
        s32 texture = self->textures[self->frame];
        if (texture >= 20) {
            StartIndexTrack(&self->animation, animalEyes, texture - 20, 0);
        }
    }
}

void ApplyAnimalEyeTexture(TextureSequence* self, ActorModel* model, TexturePalette* palette) {
    s32 texture = self->textures[self->frame];
    if (texture >= 20) {
        texture = SampleIndexTrack(&self->animation);
    }
    model->SetTexture(0, palette->Entry(texture));
}

void AdvanceAnimalEyeAnimation(TextureSequence* self) {
    if (self->textures[self->frame] >= 20) {
        TickIndexTrack(&self->animation);
    }
}

void SetCatFaceExpression(PairedTextures* self, s32 frame) {
    if (frame != 11) {
        self->frame = frame;
        self->textures = lbl_8029FCB4[self->character - 0x29];
        const TexturePair& pair = self->textures[self->frame];
        if (pair.first >= 20) {
#ifdef AWL_HOST
            StartIndexTrack(&self->eyes, animalEyes, pair.first - 20, 0);
#else
            StartIndexTrack(&self->first, animalEyes, pair.first - 20, 0);
#endif
        }
        if (pair.second >= 20) {
#ifdef AWL_HOST
            StartIndexTrack(&self->mouth, animalMouth, pair.second - 20, 0);
#else
            StartIndexTrack(&self->second, animalMouth, pair.second - 20, 0);
#endif
        }
    }
}
}
