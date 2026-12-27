#include "game/FaceAnimation.h"
#include "game/ActorModel.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Texture.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
#include "game/SaveGame.h"
typedef ResidentExpression TextureSequence;
typedef ResidentFace FaceAnimation;
#else
struct TextureAnimation {
    u8 data[0x10];
};

struct TextureSequence {
    s32 frame;
    const s32* textures;
    TextureAnimation animation;
};

struct FaceAnimation {
    AnimationPair current;
    s32 expression;
    u8 unknown[4];
    s32 character;
    TextureAnimation eyes;
    TextureAnimation mouth;
};
#endif

extern "C" {
#ifdef AWL_HOST
s32 SampleIndexTrack(IndexTrack*);
u32 StartIndexTrack(IndexTrack*, FrameArchive*, u32, u32);
FrameArchive* LoadFrameArchive(FrameArchive**, const char*);
#else
s32 SampleIndexTrack(void*);
s32 StartIndexTrack(void*, s32, s32, s32);
s32 LoadFrameArchive(s32*, const char*);
#endif

extern const AnimationPair lbl_8024A8D8[];
extern const AnimationPair lbl_8024AA10[];
extern const AnimationPair sepiChild3FaceExpressions[];
extern const AnimationPair lbl_8024AC80[];
extern const AnimationPair sepiFaceExpressions[];
extern const AnimationPair darilFaceExpressions[];
extern const AnimationPair lbl_8024B028[];
extern const AnimationPair lbl_8024B160[];
extern const AnimationPair lbl_8024B298[];
extern const AnimationPair sanFaceExpressions[];
extern const AnimationPair darFaceExpressions[];
extern const AnimationPair mumuFaceExpressions[];
extern const AnimationPair floraFaceExpressions[];
extern const AnimationPair kartFaceExpressions[];
extern const AnimationPair suaFaceExpressions[];
extern const AnimationPair keseFaceExpressions[];
extern const AnimationPair ruFaceExpressions[];
extern const AnimationPair padoFaceExpressions[];
extern const AnimationPair lbl_8024BEC8[];
extern const AnimationPair rockFaceExpressions[];
extern const AnimationPair lbl_8024C138[];
extern const AnimationPair lbl_8024C270[];
extern const AnimationPair lbl_8024C3A8[];
extern const AnimationPair lbl_8024C4E0[];
extern const AnimationPair rumi1FaceExpressions[];
extern const AnimationPair namiFaceExpressions[];
extern const AnimationPair gafaFaceExpressions[];
extern const AnimationPair lbl_8024C9C0[];
extern const AnimationPair lbl_8024CAF8[];
extern const AnimationPair lbl_8024CC30[];
extern const AnimationPair takaFaceExpressions[];
extern const AnimationPair lbl_8024CEA0[];
extern const AnimationPair boyFaceExpressions[];
extern const AnimationPair romaFaceExpressions[];
extern const AnimationPair kuriFaceExpressions[];
extern const AnimationPair besuFaceExpressions[];
extern const AnimationPair teiFaceExpressions[];
extern const AnimationPair gariFaceExpressions[];
extern const AnimationPair pasaFaceExpressions[];
extern const AnimationPair banFaceExpressions[];
extern const AnimationPair moiFaceExpressions[];
extern const AnimationPair sebaFaceExpressions[];
extern const AnimationPair mashFaceExpressions[];
extern const AnimationPair mkmkFaceExpressions[];
extern const AnimationPair lbl_8024DE78[];
extern const AnimationPair lbl_8024DFB0[];
extern const AnimationPair ninaFaceExpressions[];
extern const AnimationPair guraFaceExpressions[];
extern const AnimationPair gusuFaceExpressions[];
extern const AnimationPair godiFaceExpressions[];
extern const AnimationPair sepiChild0FaceExpressions[];
extern const AnimationPair neutralCharacterExpressions[];
extern const s32 calfEyeExpressions[];
extern const s32 maleCattleEyeExpressions[];
extern const s32 femaleCattleEyeExpressions[];
extern const s32 lbl_8024E778[];
extern const s32 lbl_8024E7A0[];
extern const s32 lbl_8024E7C8[];
extern const s32 lbl_8024E7F0[];
extern const s32 lbl_8024E818[];
extern const s32 lbl_8024E840[];
extern const s32 lbl_8024E868[];
extern const s32 lbl_8024E890[];
extern const s32 lbl_8024E8B8[];
extern const s32 lbl_8024E8E0[];
extern const s32 lbl_8024E908[];
extern const s32 lbl_8024E930[];
extern const s32 lbl_8024E958[];
extern const s32 lbl_8024E980[];
extern const s32 lbl_8024EBD0[];
extern const AnimationPair lbl_8024E9A8[];
extern const AnimationPair lbl_8024E9F8[];
extern const AnimationPair lbl_8024EA48[];

// Face textures vary with chapter and, for the child, the spouse.
static const AnimationPair* characters[39][6] = {
    {boyFaceExpressions, boyFaceExpressions, boyFaceExpressions, boyFaceExpressions, boyFaceExpressions, boyFaceExpressions},
    {sepiChild0FaceExpressions, sepiChild0FaceExpressions, lbl_8024A8D8, lbl_8024AA10, sepiChild3FaceExpressions, sepiChild3FaceExpressions},
    {sepiFaceExpressions, sepiFaceExpressions, sepiFaceExpressions, sepiFaceExpressions, sepiFaceExpressions, sepiFaceExpressions},
    {mumuFaceExpressions, mumuFaceExpressions, mumuFaceExpressions, mumuFaceExpressions, mumuFaceExpressions, mumuFaceExpressions},
    {namiFaceExpressions, namiFaceExpressions, namiFaceExpressions, namiFaceExpressions, namiFaceExpressions, namiFaceExpressions},
    {moiFaceExpressions, moiFaceExpressions, moiFaceExpressions, moiFaceExpressions, moiFaceExpressions, moiFaceExpressions},
    {kartFaceExpressions, kartFaceExpressions, kartFaceExpressions, kartFaceExpressions, kartFaceExpressions, kartFaceExpressions},
    {takaFaceExpressions, takaFaceExpressions, takaFaceExpressions, takaFaceExpressions, takaFaceExpressions, takaFaceExpressions},
    {romaFaceExpressions, romaFaceExpressions, romaFaceExpressions, romaFaceExpressions, romaFaceExpressions, romaFaceExpressions},
    {lbl_8024C3A8, lbl_8024C3A8, rumi1FaceExpressions, rumi1FaceExpressions, rumi1FaceExpressions, rumi1FaceExpressions},
    {sebaFaceExpressions, sebaFaceExpressions, sebaFaceExpressions, sebaFaceExpressions, sebaFaceExpressions, sebaFaceExpressions},
    {suaFaceExpressions, suaFaceExpressions, suaFaceExpressions, suaFaceExpressions, suaFaceExpressions, suaFaceExpressions},
    {kuriFaceExpressions, kuriFaceExpressions, kuriFaceExpressions, kuriFaceExpressions, kuriFaceExpressions, kuriFaceExpressions},
    {lbl_8024C9C0, lbl_8024CAF8, lbl_8024CC30, lbl_8024CEA0, lbl_8024CEA0, lbl_8024CEA0},
    {guraFaceExpressions, guraFaceExpressions, guraFaceExpressions, guraFaceExpressions, guraFaceExpressions, guraFaceExpressions},
    {sanFaceExpressions, sanFaceExpressions, sanFaceExpressions, sanFaceExpressions, sanFaceExpressions, sanFaceExpressions},
    {lbl_8024DE78, lbl_8024DE78, lbl_8024DE78, lbl_8024DFB0, lbl_8024DFB0, lbl_8024DFB0},
    {gariFaceExpressions, gariFaceExpressions, gariFaceExpressions, gariFaceExpressions, gariFaceExpressions, gariFaceExpressions},
    {ninaFaceExpressions, ninaFaceExpressions, ninaFaceExpressions, ninaFaceExpressions, ninaFaceExpressions, ninaFaceExpressions},
    {darilFaceExpressions, darilFaceExpressions, darilFaceExpressions, darilFaceExpressions, darilFaceExpressions, darilFaceExpressions},
    {gusuFaceExpressions, gusuFaceExpressions, gusuFaceExpressions, gusuFaceExpressions, gusuFaceExpressions, gusuFaceExpressions},
    {godiFaceExpressions, godiFaceExpressions, godiFaceExpressions, godiFaceExpressions, godiFaceExpressions, godiFaceExpressions},
    {keseFaceExpressions, keseFaceExpressions, keseFaceExpressions, keseFaceExpressions, keseFaceExpressions, keseFaceExpressions},
    {pasaFaceExpressions, pasaFaceExpressions, pasaFaceExpressions, pasaFaceExpressions, pasaFaceExpressions, pasaFaceExpressions},
    {teiFaceExpressions, teiFaceExpressions, teiFaceExpressions, teiFaceExpressions, teiFaceExpressions, teiFaceExpressions},
    {ruFaceExpressions, ruFaceExpressions, ruFaceExpressions, ruFaceExpressions, ruFaceExpressions, ruFaceExpressions},
    {rockFaceExpressions, rockFaceExpressions, rockFaceExpressions, rockFaceExpressions, rockFaceExpressions, rockFaceExpressions},
    {gafaFaceExpressions, gafaFaceExpressions, gafaFaceExpressions, gafaFaceExpressions, gafaFaceExpressions, gafaFaceExpressions},
    {floraFaceExpressions, floraFaceExpressions, floraFaceExpressions, floraFaceExpressions, floraFaceExpressions, floraFaceExpressions},
    {besuFaceExpressions, besuFaceExpressions, besuFaceExpressions, besuFaceExpressions, besuFaceExpressions, besuFaceExpressions},
    {mashFaceExpressions, mashFaceExpressions, mashFaceExpressions, mashFaceExpressions, mashFaceExpressions, mashFaceExpressions},
    {padoFaceExpressions, padoFaceExpressions, padoFaceExpressions, padoFaceExpressions, padoFaceExpressions, padoFaceExpressions},
    {neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions},
    {neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions},
    {neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions},
    {mkmkFaceExpressions, mkmkFaceExpressions, mkmkFaceExpressions, mkmkFaceExpressions, mkmkFaceExpressions, mkmkFaceExpressions},
    {banFaceExpressions, banFaceExpressions, banFaceExpressions, banFaceExpressions, banFaceExpressions, banFaceExpressions},
    {darFaceExpressions, darFaceExpressions, darFaceExpressions, darFaceExpressions, darFaceExpressions, darFaceExpressions},
    {neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions, neutralCharacterExpressions},
};
static const AnimationPair* childSpouse3[6] = {lbl_8024AC80, lbl_8024AC80, lbl_8024B028,
                                               lbl_8024B160, lbl_8024B298, lbl_8024B298};
static const AnimationPair* childSpouse4[6] = {lbl_8024BEC8, lbl_8024BEC8, lbl_8024C138,
                                               lbl_8024C270, lbl_8024C4E0, lbl_8024C4E0};
static const AnimationPair* childDefault[6] = {sepiChild0FaceExpressions, sepiChild0FaceExpressions, lbl_8024A8D8,
                                               lbl_8024AA10, sepiChild3FaceExpressions, sepiChild3FaceExpressions};
const s32* lbl_8029FC08[] = {
    maleCattleEyeExpressions, femaleCattleEyeExpressions, maleCattleEyeExpressions, femaleCattleEyeExpressions, calfEyeExpressions, calfEyeExpressions,
    maleCattleEyeExpressions, femaleCattleEyeExpressions, maleCattleEyeExpressions, femaleCattleEyeExpressions, calfEyeExpressions, calfEyeExpressions,
    maleCattleEyeExpressions, femaleCattleEyeExpressions, maleCattleEyeExpressions, femaleCattleEyeExpressions, calfEyeExpressions, calfEyeExpressions,
    maleCattleEyeExpressions, femaleCattleEyeExpressions, maleCattleEyeExpressions, femaleCattleEyeExpressions, calfEyeExpressions, calfEyeExpressions,
    lbl_8024E778, lbl_8024E7A0, lbl_8024E7A0, lbl_8024E7C8,
};
const s32* lbl_8029FC78[] = {
    lbl_8024E7F0, lbl_8024E7F0, lbl_8024E818, lbl_8024E868, lbl_8024E840,
};
const s32* lbl_8029FC8C[] = {
    lbl_8024E890, lbl_8024E8B8, lbl_8024EBD0, lbl_8024EBD0, lbl_8024EBD0,
    lbl_8024E8E0, lbl_8024E908, lbl_8024E930, lbl_8024E958, lbl_8024E980,
};
const AnimationPair* lbl_8029FCB4[] = {
    lbl_8024E9A8,
    lbl_8024E9F8,
    lbl_8024EA48,
};
static char eyesPath[] = "char_com_eye.tam";
static char mouthPath[] = "char_com_mouth.tam";
static char animalEyesPath[] = "chanml_com_eye.tam";
static char animalMouthPath[] = "chanml_com_mouth.tam";
#ifdef AWL_HOST
extern FrameArchive* characterEyes;
extern FrameArchive* characterMouth;
extern FrameArchive* animalEyes;
extern FrameArchive* animalMouth;
#else
extern s32 characterEyes;
extern s32 characterMouth;
extern s32 animalEyes;
extern s32 animalMouth;
extern void* gSaveGame;
#endif

void LoadCommonFaceAnimations() {
    gClock->Chapter();
    LoadFrameArchive(&characterEyes, eyesPath);
    LoadFrameArchive(&characterMouth, mouthPath);
    LoadFrameArchive(&animalEyes, animalEyesPath);
    LoadFrameArchive(&animalMouth, animalMouthPath);
}

void ApplyCharacterFaceTextures(FaceAnimation* self, ActorModel* model, TexturePalette* eyes,
                 TexturePalette* mouth, TexturePalette* extra) {
    s32 first;
    s32 second;
    if (self->expression < 0) {
        first = self->current.first;
        second = self->current.second;
        if (first >= 0x3A) {
            first = SampleIndexTrack(&self->eyes);
        }
        if (second >= 0x24) {
            second = SampleIndexTrack(&self->mouth);
        }
    } else {
        first = SampleIndexTrack(&self->eyes);
        second = SampleIndexTrack(&self->mouth);
    }
    model->SetTexture(0, eyes->Entry(first));
    model->SetTexture(1, mouth->Entry(second));
    if (self->character == 0x16) {
        s32 third;
        switch (first) {
        default:
            third = 1;
            break;
        case 0xF:
            third = 2;
            break;
        case 0x37:
        case 0x38:
        case 0x39:
            third = 3;
            break;
        }
        model->SetTexture(2, extra->Entry(third));
    }
}

const AnimationPair* GetCharacterExpressionTable(void*, s32 character) {
    u32 chapter = gClock->Chapter();
    if (character == 1) {
#ifdef AWL_HOST
        switch (gSaveGame->spouse) {
#else
        switch (Field<s32>(gSaveGame, 0x27E54)) {
#endif
        default:
        case 2:
            return childDefault[chapter];
        case 3:
            return childSpouse3[chapter];
        case 4:
            return childSpouse4[chapter];
        }
    }
    return characters[character][chapter];
}

void SetLivestockEyeExpression(TextureSequence* self, s32 character, s32 frame) {
    if (frame != 11) {
        self->frame = frame;
        self->textures = lbl_8029FC08[character];
        s32 texture = self->textures[self->frame];
        if (texture >= 20) {
            StartIndexTrack(&self->animation, animalEyes, texture - 20, 0);
        }
    }
}

void SetPoultryEyeExpression(TextureSequence* self, s32 character, s32 frame) {
    if (frame != 11) {
        self->frame = frame;
        self->textures = lbl_8029FC78[character];
        s32 texture = self->textures[self->frame];
        if (texture >= 20) {
            StartIndexTrack(&self->animation, animalEyes, texture - 20, 0);
        }
    }
}
}
