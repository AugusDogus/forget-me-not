#include "game/Field.h"
#include "game/Item.h"
#include "game/Motion.h"
#include "game/PackedArray.h"
#include "game/ResidentChildModel.h"
#include "game/RoomActors.h"

struct HeldItem {
    HeldItem();
    virtual ~HeldItem();
    s32 actor;
    s32 item;
    GplInstance* instance;
};

struct ActionState {
    s32 action;
};

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef ResidentResources DisplayModel;
typedef ResidentPlayback ActorAnimation;
typedef ResidentFace ActorFace;
typedef ResidentSlot ActorDisplay;
typedef ResidentExpression TextureSequence;
typedef ResidentExpressions PairedTextures;
typedef SmallResidentSlot AnimalDisplay;
typedef LargeResidentSlot CatDisplay;
#else
struct DisplayModel {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    void* animation;
    u8 field20[0x24];
};

struct ActorAnimation {
    u8 data[0xCC];
    ResidentChildModelStorage* childStorage;
};

struct ActorFace {
    u8 field00[0xC];
    void* animation;
    u8 field10[0x28];
};

struct ActorDisplay {
    u32 field00;
    s32 id, variant;
    bool active;
    DisplayModel resources;
    ActorAnimation playback;
    ActorFace face;
    bool field15C, field15D, testOcclusion, alternateDraw;
};

struct TextureAnimation {
    u8 data[0x10];
};

struct TextureSequence {
    s32 frame;
    const s32* textures;
    TextureAnimation animation;
};

struct TexturePair;

struct PairedTextures {
    s32 frame;
    const TexturePair* textures;
    s32 character;
    TextureAnimation first, second;
};

struct AnimalDisplay : ActorDisplay {
    u8 link[0x1C];
    TextureSequence expression;
};

struct CatDisplay : ActorDisplay {
    u8 link[0x1C];
    PairedTextures expression;
};

#endif

extern "C" {
const MotionStep* SelectPlayerMotionWithDefaultMode(ActionState*, s32, s32, s32, s32, u8);
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
const MotionStep* SelectHorseActionMotion(ActionState*, s32, u8);
const MotionStep* SelectCowActionMotion(ActionState*, s32, u8);
const MotionStep* SelectSheepGoatActionMotion(ActionState*, s32, u8);
const MotionStep* SelectPoultryActionMotion(ActionState*, s32, u8, u8);
const MotionStep* SelectDogActionMotion(ActionState*, s32, s32);
const MotionStep* SelectHiActorMotion(ActionState*, s32, s32);
const MotionStep* SelectCatMotion(ActionState*, s32, s32);
void ApplyLivestockPalettes(DisplayModel*, s32);
#ifdef AWL_HOST
u8 GetCharacterLookAtJoint(s32, s32);
#else
s32 GetCharacterLookAtJoint(s32, s32);
#endif
void SetCharacterFaceExpression(ActorFace*, s32);
void SetFaceSpeakingState(ActorFace*, u8);
void AdvanceCharacterFaceAnimation(ActorFace*);
void SetLivestockEyeExpression(TextureSequence*, s32, s32);
void SetPoultryEyeExpression(TextureSequence*, s32, s32);
void SetPetOrWildAnimalEyeExpression(TextureSequence*, s32, s32);
void AdvanceAnimalEyeAnimation(TextureSequence*);
void SetCatFaceExpression(PairedTextures*, s32);
void AdvanceCatFaceAnimation(PairedTextures*);
u32 GetPackedArrayValue(const PackedArray*, u32);
ResidentSave* FindSavedResident(void*, s32);
s32 GetResidentActorForSlot(s32);
void MarkResidentStatTopic(ResidentSave*);
void RelaxActorModelCorrection(ActorModel*, u32, f32);
void PlayPlayerActionVariant(ActorDisplay*, s32, s32, s32, s32, u8);
void PlayActorMotionSequence(ActorDisplay*, const MotionStep*);
void ChangeMotionSequence(ActorAnimation*, const MotionStep*);
void SetMotionSequenceSpeed(ActorAnimation*, f32);
void UpdateMotionSequence(ActorAnimation*);
void SetMotionChildObject(ActorAnimation*, GplInstance*);
void SetMotionChildAttachment(ActorAnimation*, ActorModel*);
extern void* gSaveGame;

u8 IsOtherResidentRandomRouteActive(const RoomActors* self) {
#ifdef AWL_HOST
    return self->groups.Get(1) != 0;
#else
    return static_cast<u8>(GetPackedArrayValue(&Field<PackedArray>(self, 0xC4), 1) != 0);
#endif
}

u8 IsResident13RandomRouteActive(const RoomActors* self) {
#ifdef AWL_HOST
    return self->groups.Get(0) != 0;
#else
    return static_cast<u8>(GetPackedArrayValue(&Field<PackedArray>(self, 0xC4), 0) != 0);
#endif
}

void MarkAllResidentStatTopics(void*) {
    void* save = gSaveGame;
    for (s32 slot = 1; slot < 34; ++slot) {
        MarkResidentStatTopic(FindSavedResident(save, GetResidentActorForSlot(slot)));
    }
}

bool IsChildInterestType4Pending(const RoomActors* self) {
#ifdef AWL_HOST
    return (self->childInterestFlags & 1) != 0;
#else
    return (Field<u32>(self, 0x88) & 1) != 0;
#endif
}

bool IsResidentHeldItemSlotFree(const HeldItem* self) {
    bool available = false;
    if (self->actor == -1 && self->item == NoItem) {
        available = true;
    }
    return available;
}

void AdvanceResidentModelAnimation(ActorDisplay* self) {
    UpdateMotionSequence(&self->playback);
    AdvanceCharacterFaceAnimation(&self->face);
}

void PlayPlayerActionMotion(ActorDisplay* self, s32 action, s32 actor, s32 item, s32 target, s32 mode) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectPlayerActionMotion(&selector, action, actor, item, target, mode, 0));
}

void PlayPlayerActionMotionAtSpeed(ActorDisplay* self, s32 action, s32 actor, s32 item, s32 target, s32 mode,
                                   f32 speed) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectPlayerActionMotion(&selector, action, actor, item, target, mode, 0));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayPlayerActionVariantAtSpeed(ActorDisplay* self, s32 action, s32 actor, s32 item, s32 target, u8 alternate,
                                    f32 speed) {
    PlayPlayerActionVariant(self, action, actor, item, target, alternate);
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayPlayerActionVariant(ActorDisplay* self, s32 action, s32 actor, s32 item, s32 target, u8 alternate) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectPlayerMotionWithDefaultMode(&selector, action, actor, item, target, alternate));
}

void PlayHorseActionMotion(ActorDisplay* self, s32 action, u8 alternate) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectHorseActionMotion(&selector, action, alternate));
}

void PlayHorseActionMotionAtSpeed(ActorDisplay* self, s32 action, u8 alternate, f32 speed) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectHorseActionMotion(&selector, action, alternate));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayCowActionMotion(ActorDisplay* self, s32 kind, s32 action, u8 sick) {
    ActionState selector;
    selector.action = kind;
    PlayActorMotionSequence(self, SelectCowActionMotion(&selector, action, sick));
}

void PlayCowActionMotionAtSpeed(ActorDisplay* self, s32 kind, s32 action, u8 sick, f32 speed) {
    ActionState selector;
    selector.action = kind;
    PlayActorMotionSequence(self, SelectCowActionMotion(&selector, action, sick));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlaySheepActionMotion(ActorDisplay* self, s32, s32 action, u8 sick) {
    ActionState selector;
    selector.action = 0x1D;
    PlayActorMotionSequence(self, SelectSheepGoatActionMotion(&selector, action, sick));
}

void PlaySheepActionMotionAtSpeed(ActorDisplay* self, s32, s32 action, u8 sick, f32 speed) {
    ActionState selector;
    selector.action = 0x1D;
    PlayActorMotionSequence(self, SelectSheepGoatActionMotion(&selector, action, sick));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayBirdActionMotion(ActorDisplay* self, s32 variant, s32 action, u8 sick, u8 obstructed) {
    ActionState selector;
    selector.action = variant;
    PlayActorMotionSequence(self, SelectPoultryActionMotion(&selector, action, sick, obstructed));
}

void PlayBirdActionMotionAtSpeed(ActorDisplay* self, s32 variant, s32 action, u8 sick, u8 obstructed, f32 speed) {
    ActionState selector;
    selector.action = variant;
    PlayActorMotionSequence(self, SelectPoultryActionMotion(&selector, action, sick, obstructed));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayDogActionMotionAtSpeed(ActorDisplay* self, s32 action, f32 speed, s32 alternate) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectDogActionMotion(&selector, action, alternate));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayActor38ActionMotion(ActorDisplay* self, s32 action, s32 state) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectHiActorMotion(&selector, action, state));
}

void PlayCatActionMotionAtSpeed(ActorDisplay* self, s32 action, s32 state, f32 speed) {
    ActionState selector;
    PlayActorMotionSequence(self, SelectCatMotion(&selector, action, state));
    SetMotionSequenceSpeed(&self->playback, speed);
}

void PlayActorMotionSequence(ActorDisplay* self, const MotionStep* sequence) {
    ChangeMotionSequence(&self->playback, sequence);
}

void PlayActorMotionSequenceAtSpeed(ActorDisplay* self, const MotionStep* sequence, f32 speed) {
    ChangeMotionSequence(&self->playback, sequence);
    SetMotionSequenceSpeed(&self->playback, speed);
}

void SetActorDisplayExpression(ActorDisplay* self, s32 expression) {
    SetCharacterFaceExpression(&self->face, expression);
}

void SetActorDisplaySpeaking(ActorDisplay* self, u8 speaking) {
    SetFaceSpeakingState(&self->face, speaking);
}

void SetActorDisplayHeldItem(ActorDisplay* self, GplInstance* object) {
    SetMotionChildObject(&self->playback, object);
}

void SetActorDisplayHeldModel(ActorDisplay* self, ActorModel* model) {
    SetMotionChildAttachment(&self->playback, model);
}

void RelaxActorDisplayGaze(ActorDisplay* self, f32 blend) {
    RelaxActorModelCorrection(self->resources.model, GetCharacterLookAtJoint(self->id, self->variant), blend);
}

void AdvanceAnimalModelAnimation(AnimalDisplay* self) {
    UpdateMotionSequence(&self->playback);
    AdvanceAnimalEyeAnimation(&self->expression);
}

void SetLivestockModelTextureFrame(AnimalDisplay* self, s32 kind, s32 frame) {
    SetLivestockEyeExpression(&self->expression, kind, frame);
}

void SetBirdModelTextureFrame(AnimalDisplay* self, s32 variant, s32 frame) {
    SetPoultryEyeExpression(&self->expression, variant, frame);
}

void SetDogModelTextureFrame(AnimalDisplay* self, s32 character, s32 frame) {
    SetPetOrWildAnimalEyeExpression(&self->expression, character, frame);
}

void RefreshLivestockModelTextures(AnimalDisplay* self) {
    ApplyLivestockPalettes(&self->resources, self->id - 0x31);
}

void AdvanceCatModelAnimation(CatDisplay* self) {
    UpdateMotionSequence(&self->playback);
    AdvanceCatFaceAnimation(&self->expression);
}

void SetCatModelTextureFrame(CatDisplay* self, s32 frame) {
    SetCatFaceExpression(&self->expression, frame);
}
}
