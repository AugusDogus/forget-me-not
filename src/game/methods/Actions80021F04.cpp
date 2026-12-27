#include "game/WorldLighting.h"
#ifdef AWL_HOST
#include <new>
#endif

extern "C" LightAnimation* ConstructLightAnimation(LightAnimation* animation) {
#ifdef AWL_HOST
    return new (animation) LightAnimation;
#else
    // Each track gets its start time only when playback begins.
    const LightCurve defaults;
    animation->color.data = defaults.data;
    animation->color.time = defaults.time;
    animation->color.speed = defaults.speed;
    animation->angle.data = defaults.data;
    animation->angle.time = defaults.time;
    animation->angle.speed = defaults.speed;
    animation->width.data = defaults.data;
    animation->width.time = defaults.time;
    animation->width.speed = defaults.speed;
    animation->distance.data = defaults.data;
    animation->distance.time = defaults.time;
    animation->distance.speed = defaults.speed;
    animation->x.data = defaults.data;
    animation->x.time = defaults.time;
    animation->x.speed = defaults.speed;
    animation->y.data = defaults.data;
    animation->y.time = defaults.time;
    animation->y.speed = defaults.speed;
    animation->z.data = defaults.data;
    animation->z.time = defaults.time;
    animation->z.speed = defaults.speed;
    animation->rotation.data = defaults.data;
    animation->rotation.time = defaults.time;
    animation->rotation.speed = defaults.speed;
    return animation;
#endif
}

#include "game/CharacterArchive.h"
#include "game/FaceAnimation.h"
#include "game/FileManager.h"
#include "game/LightingTask.h"
#include "game/Motion.h"
#include "game/ObjectTree.h"
#include "game/RoomObjects.h"

struct ActionState {
    s32 action;
};

struct MotionSelectors {
    ActionState player, cow, horse, animal, poultry;
};

struct ActionContext {
    virtual ~ActionContext();
    s32 kind;
    s32 parameters[2];
};

struct CharacterResources {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    FrameArchive* animation;
    u32 field20;
    GplInstance* object;
};

struct FrameTrack;

struct IndexTrack {
    FrameTrack* track;
    u32 start;
    f32 time, speed;
};

struct FaceAnimation {
    AnimationPair current;
    s32 expression;
    FrameArchive* animation;
    s32 character;
    IndexTrack eyes, mouth;
    bool speaking;
};

struct PairedTextures {
    s32 frame;
    const AnimationPair* textures;
    s32 character;
    IndexTrack eyes, mouth;
};

extern "C" {
void RelocateObjectTreeData(ObjectTreeData*);
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
s32 GetPlayerMotionAction(ActionState*, s32);
const MotionStep* SelectHorseActionMotion(ActionState*, s32, u8);
s32 GetHorseMotionAction(ActionState*, s32);
const MotionStep* SelectCowActionMotion(ActionState*, s32, u8);
s32 GetCowMotionAction(ActionState*, s32);
const MotionStep* SelectSheepGoatActionMotion(ActionState*, s32, u8);
s32 GetSheepAndGoatMotionAction(ActionState*, s32);
const MotionStep* SelectPoultryMotionForState(ActionState*, s32, u8, u8);
const MotionStep* SelectHiActorMotion(u8*, s32, s32);
s32 GetHiActorMotionAction(u8*, s32);
const MotionStep* SelectCatMotion(u8*, s32, s32);
s32 GetCatMotionAction(u8*, s32);
const MotionStep* SelectLizardMotion(u8*, s32, s32);
s32 GetLizardMotionAction(u8*, s32);
const MotionStep* SelectMouseMotion(u8*, s32);
s32 GetMouseMotionAction(u8*, s32);
const MotionStep* SelectTanukiMotion(u8*, s32, s32, u8);
s32 GetTanukiMotionAction(u8*, s32);
const MotionStep* SelectTurtleMotion(u8*, s32, s32);
s32 GetTurtleMotionAction(u8*, s32);
const MotionStep* SelectOwlMotion(u8*, s32);
s32 GetDefaultOwlMotionAction();
void GetLivestockModelDimensions(s32, f32*, f32*, f32*, f32*);
void SetCharacterFaceExpression(FaceAnimation*, s32);
void SetCatFaceExpression(PairedTextures*, s32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
void TickIndexTrack(IndexTrack*);
void RelocateFogData(FogData*);
void RelocateLightTable(LightTable*);
void RelocateAmbientLightData(AmbientData*);
void* LoadManagedFile(FileManager*, const char*);
void ReleaseManagedFile(FileManager*, void*);
void ReleaseActorModel(ActorModel**);
void ReleaseGplInstance(GplInstance**);
void ReleaseFrameArchive(FrameArchive**);
void BuildAxisRotationMatrix(Mtx, char, f32);
extern FrameArchive* characterEyes;
extern FrameArchive* characterMouth;
extern FrameArchive* animalEyes;
extern FrameArchive* animalMouth;
extern FileManager* gFilesAlias;
extern TaskManager* gTasksAlias;

void LoadMapLightTable(WorldLighting*, LightTable** table, const char* path) {
    *table = static_cast<LightTable*>(LoadManagedFile(gFilesAlias, path));
    RelocateLightTable(*table);
}

void LoadMapAmbientData(WorldLighting*, AmbientData** ambient, const char* path) {
    *ambient = static_cast<AmbientData*>(LoadManagedFile(gFilesAlias, path));
    RelocateAmbientLightData(*ambient);
}

void LoadMapFogData(WorldLighting*, FogData** fog, const char* path) {
    *fog = static_cast<FogData*>(LoadManagedFile(gFilesAlias, path));
    RelocateFogData(*fog);
}

s32 BeginWorldLightingUpdate(LightingTask* self, u32) {
    RegisterUpdateTask(*gTasksAlias, self, 0xFF);
    return 0;
}

void LoadMapDoorTree(DoorList* self, const char* path) {
    self->tree = static_cast<ObjectTreeData*>(LoadManagedFile(gFilesAlias, path));
    RelocateObjectTreeData(self->tree);
}

void ReleaseMapDoorTree(DoorList* self) {
    ReleaseManagedFile(gFilesAlias, self->tree);
    self->tree = NULL;
}

RoomPiece::ParentMatrix GetRoomObjectParentPosition(RoomPiece* self, Vec* out) {
    out->x = self->parent[0][3];
    out->y = self->parent[1][3];
    RoomPiece::ParentMatrix parent = self->parent;
    out->z = parent[2][3];
    return parent;
}

MtxPtr BuildRoomObjectMatrix(RoomPiece* self, Mtx out) {
    BuildAxisRotationMatrix(out, 'Y', self->rotation.y);
    PSMTXConcat(self->parent, out, out);
    out[0][3] += self->position.x;
    out[1][3] += self->position.y;
    out[2][3] += self->position.z;
    return out;
}

const MotionStep* SelectPoultryMotionByKind(MotionSelectors* self, s32 kind, s32 state,
                                            u8 alternate, u8 special) {
    self->poultry.action = kind;
    return SelectPoultryMotionForState(&self->poultry, state, alternate, special);
}

const MotionStep* SelectPlayerMotionForState(ActionState* self, s32 state, s32 item, s32 target) {
    return SelectPlayerActionMotion(self, GetPlayerMotionAction(self, state), 0x35, item, target, 4, 0);
}

const MotionStep* SelectPlayerMotionWithDefaultMode(ActionState* self, s32 action, s32 actor,
                                                    s32 item, s32 target, u8 alternate) {
    return SelectPlayerActionMotion(self, action, actor, item, target, 4, alternate);
}

s32 GetPlayerModeMotionColumn(ActionState*, s32 mode) {
    switch (mode) {
    default:
        return 2;
    case 0:
        return 0;
    case 1:
        return 1;
    }
}

const MotionStep* SelectHorseMotionForState(ActionState* self, s32 state, u8 alternate) {
    return SelectHorseActionMotion(self, GetHorseMotionAction(self, state), alternate);
}

bool GetHorseMotionColumn(ActionState*, u8 alternate) {
    return alternate != 0;
}

const MotionStep* SelectCowMotionForState(ActionState* self, s32 state, u8 alternate) {
    return SelectCowActionMotion(self, GetCowMotionAction(self, state), alternate);
}

const MotionStep* SelectSheepGoatMotionForState(ActionState* self, s32 state, u8 alternate) {
    return SelectSheepGoatActionMotion(self, GetSheepAndGoatMotionAction(self, state), alternate);
}

s32 GetResidentMotionOverrideGroup(ActionState*, s32 state) {
    switch (state) {
    case 0x18:
        return 0;
    case 0x1F:
        return 1;
    case 0x20:
        return 2;
    case 0x38:
        return 3;
    default:
        return 5;
    }
}

s32 GetResidentMotionOverrideRow(ActionState*, s32 motion) {
    switch (motion) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 6:
        return 3;
    default:
        return 5;
    }
}

s32 GetResidentMotionVariant(const ActionContext* context) {
    if (context->kind == 2) {
        return context->parameters[0];
    }
    return -1;
}

const MotionStep* SelectHybridPlantMotionForState(u8* selector, s32 state, s32 alternate) {
    return SelectHiActorMotion(selector, GetHiActorMotionAction(selector, state), alternate);
}

const MotionStep* SelectCatMotionForState(u8* selector, s32 state, s32 alternate) {
    return SelectCatMotion(selector, GetCatMotionAction(selector, state), alternate);
}

const MotionStep* SelectLizardMotionForState(u8* selector, s32 state, s32 alternate) {
    return SelectLizardMotion(selector, GetLizardMotionAction(selector, state), alternate);
}

const MotionStep* SelectMouseMotionForState(u8* selector, s32 state) {
    return SelectMouseMotion(selector, GetMouseMotionAction(selector, state));
}

const MotionStep* SelectTanukiMotionForState(u8* selector, s32 state, s32 alternate, u8 variant) {
    return SelectTanukiMotion(selector, GetTanukiMotionAction(selector, state), alternate, variant);
}

const MotionStep* SelectTurtleMotionForState(u8* selector, s32 state, s32 alternate) {
    return SelectTurtleMotion(selector, GetTurtleMotionAction(selector, state), alternate);
}

const MotionStep* GetDefaultOwlMotion(u8* selector) {
    return SelectOwlMotion(selector, GetDefaultOwlMotionAction());
}

void ReleaseCharacterModel(CharacterResources* self) {
    ReleaseActorModel(&self->model);
    if (self->object != NULL) {
        ReleaseGplInstance(&self->object);
    }
}

f32 GetLivestockModelScale(s32 variant) {
    f32 scale;
    GetLivestockModelDimensions(variant, &scale, NULL, NULL, NULL);
    return scale;
}

void ReleaseSharedFaceAnimations() {
    ReleaseFrameArchive(&animalMouth);
    animalMouth = NULL;
    ReleaseFrameArchive(&animalEyes);
    animalEyes = NULL;
    ReleaseFrameArchive(&characterMouth);
    characterMouth = NULL;
    ReleaseFrameArchive(&characterEyes);
    characterEyes = NULL;
}

void InitializeCharacterFace(FaceAnimation* self, s32 character) {
    self->character = character;
    self->current.first = 0x13;
    self->current.second = 0xF;
    self->animation = NULL;
    self->expression = -1;
    self->speaking = false;
    SetCharacterFaceExpression(self, 0);
}

void AdvanceCharacterFaceAnimation(FaceAnimation* self) {
    if (self->current.first >= 0x3A || self->expression >= 0) {
        TickIndexTrack(&self->eyes);
    }
    if ((self->current.second >= 0x24 && self->speaking) || self->expression >= 0) {
        TickIndexTrack(&self->mouth);
    }
}

void InitializeCatFace(PairedTextures* self, s32 character) {
    self->character = character;
    SetCatFaceExpression(self, 0);
}

void AdvanceCatFaceAnimation(PairedTextures* self) {
    const AnimationPair& pair = self->textures[self->frame];
    if (pair.first >= 0x14) {
        TickIndexTrack(&self->eyes);
    }
    if (pair.second >= 0x14) {
        TickIndexTrack(&self->mouth);
    }
}
}
