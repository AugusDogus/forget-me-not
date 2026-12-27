#include "game/Motion.h"
#include "game/ResidentSlot.h"

struct MotionRequest {
    MotionRequest() : actor(0x1D) {}

    s32 field00[3];
    s32 actor;
    s32 field10[4];
};

// All ones select the default effect, child, blend and expression.
static const u32 defaultMotionOptions = (0xFF << 19) | (0x7F << 11) | (0x1F << 6) | 0x3F;
static const MotionStep initialMotion[] = {
    {MotionStep::Hold << 10, defaultMotionOptions, 0},
    {~0u, ~0u, 0},
};

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
#else
struct SmallResidentSlot : ResidentSlot {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    u8 expression[0x18];
    void* storage;
};

struct LargeResidentSlot : ResidentSlot {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    u8 expression[0x2C];
    void* storage;
};

struct ResidentSlots {
    u8 field00[0x4C];
    ResidentSlot residents[39];
};
#endif

struct ResidentInfo {
    u8 field00[0xC];
    f32 scale;
};

extern "C" {
extern ResidentSlots* gResidentManager;
bool IsBarnActorId(s32);
bool IsCoopActorId(s32);
bool IsPetActorId(s32);
AnimationBank** GetMotionSlots();
const MotionStep* SelectActorMotion(MotionRequest*, s32, s32, s32, s32);
const MotionStep* SelectLivestockMotion(MotionRequest*, s32, s32, s32, s32);
const MotionStep* SelectPoultryMotionByKind(MotionRequest*, s32, s32, s32, s32);
AnimationBank* GetFishAnimationBank();
void CreateCharacterModel(ResidentResources*, s32, void*);
void CreateLivestockModel(ResidentResources*, s32, s32, s32, void*);
void CreatePoultryModel(ResidentResources*, s32, void*);
void CreateFishModel(ResidentResources*, s32);
void ReleaseCharacterModel(ResidentResources*);
f32 GetCharacterModelScale(s32);
f32 GetLivestockModelScale(s32);
f32 GetPoultryModelScale(s32);
void InitializeCharacterFace(ResidentFace*, s32);
void SetLivestockEyeExpression(void*, s32, s32);
void SetPoultryEyeExpression(void*, s32, s32);
void SetPetOrWildAnimalEyeExpression(void*, s32, s32);
void InitializeCatFace(void*, s32);
void* AcquireLivestockModelStorage(ResidentSlots*);
void* AcquireBirdModelStorage(ResidentSlots*);
void ReleaseLivestockModelStorage(ResidentSlots*, void*);
void ReleaseBirdModelStorage(ResidentSlots*, void*);
void* GetCatModelStorage(ResidentSlots*, s32);
void ReleaseCatModelStorageHook(ResidentSlots*, void*);
void* GetDogModelStorage(ResidentSlots*, s32);
void ReleaseDogModelStorageHook(ResidentSlots*, void*);
const ResidentInfo* GetFishRecord(s32);
void ResetMotionSequence(ResidentPlayback*);
void ReleaseMotionModels(ResidentPlayback*);
void StartModelMotionSequence(ResidentPlayback*, ActorModel**, AnimationBank**, const MotionStep*,
                 ResidentFace*);

static inline void FinishResident(ResidentSlot* slot, f32 scale) {
    slot->resources.model->Pose()->SetScale(scale, scale, scale);
    slot->active = true;
}

void LoadLivestockModelSlot(SmallResidentSlot* slot, s32 actor, s32 kind, s32 option) {
    MotionRequest request;
    if (!slot->active) {
        slot->id = actor;
        SetLivestockEyeExpression(&slot->expression, kind, 0);
        slot->storage = AcquireLivestockModelStorage(gResidentManager);
        CreateLivestockModel(&slot->resources, actor - 49, kind, option, slot->storage);
        ResetMotionSequence(&slot->playback);
        slot->SetChildStorage(kind == 27 ? &residentChildModels[39] : NULL);
        StartModelMotionSequence(&slot->playback, &slot->resources.model, GetMotionSlots(),
                    SelectLivestockMotion(&request, kind, 0, 0, 0), NULL);
        slot->resources.model->Pose()->flags = 0;
        FinishResident(slot, GetLivestockModelScale(kind));
    }
}

void LoadBirdModelSlot(SmallResidentSlot* slot, s32 kind) {
    MotionRequest request;
    if (!slot->active) {
        slot->id = 57;
        SetPoultryEyeExpression(&slot->expression, kind, 0);
        slot->storage = AcquireBirdModelStorage(gResidentManager);
        CreatePoultryModel(&slot->resources, kind, slot->storage);
        ResetMotionSequence(&slot->playback);
        StartModelMotionSequence(&slot->playback, &slot->resources.model, GetMotionSlots(),
                    SelectPoultryMotionByKind(&request, kind, 0, 0, 0), NULL);
        slot->resources.model->Pose()->flags = 0;
        FinishResident(slot, GetPoultryModelScale(kind));
    }
}

void LoadDogModelSlot(SmallResidentSlot* slot, s32 actor) {
    MotionRequest request;
    s32 original = actor;
    switch (actor) {
    case 75:
        actor = 39;
        break;
    case 76:
        actor = 40;
        break;
    }
    SetPetOrWildAnimalEyeExpression(&slot->expression, actor, 0);
    slot->storage = GetDogModelStorage(gResidentManager, original);
    CreateCharacterModel(&slot->resources, actor, slot->storage);
    const MotionStep* motion = SelectActorMotion(&request, actor, 0, 0, 0);
    slot->id = actor;
    slot->variant = -1;
    ResetMotionSequence(&slot->playback);
    StartModelMotionSequence(&slot->playback, &slot->resources.model, GetMotionSlots(), motion, NULL);
    slot->resources.model->Pose()->flags = 0;
    FinishResident(slot, GetCharacterModelScale(actor));
}
}

void SmallResidentSlot::Release() {
    if (active) {
        if (!storage) {
            ReleaseCharacterModel(&resources);
        } else if (IsBarnActorId(id)) {
            ReleaseLivestockModelStorage(gResidentManager, storage);
            storage = NULL;
        } else if (IsCoopActorId(id)) {
            ReleaseBirdModelStorage(gResidentManager, storage);
            storage = NULL;
        } else if (IsPetActorId(id)) {
            ReleaseDogModelStorageHook(gResidentManager, storage);
            storage = NULL;
        }
        active = false;
        id = -1;
        variant = -1;
        ReleaseMotionModels(&playback);
    }
}

extern "C" {
void LoadCatModelSlot(LargeResidentSlot* slot, s32 actor) {
    MotionRequest request;
    if (!slot->active) {
        slot->id = actor;
        InitializeCatFace(&slot->expression, actor);
        slot->storage = GetCatModelStorage(gResidentManager, actor);
        CreateCharacterModel(&slot->resources, actor, slot->storage);
        ResetMotionSequence(&slot->playback);
        StartModelMotionSequence(&slot->playback, &slot->resources.model, GetMotionSlots(),
                    SelectActorMotion(&request, actor, 0, 0, 0), NULL);
        slot->resources.model->Pose()->flags = 0;
        FinishResident(slot, GetCharacterModelScale(actor));
    }
}
}

void LargeResidentSlot::Release() {
    if (active) {
        if (!storage) {
            ReleaseCharacterModel(&resources);
        } else {
            ReleaseCatModelStorageHook(gResidentManager, storage);
            storage = NULL;
        }
        active = false;
        id = -1;
        ReleaseMotionModels(&playback);
    }
}

extern "C" {
void LoadStoredResidentSlot(StoredResidentSlot* slot, s32 kind, s32 index) {
    slot->bank = GetFishAnimationBank();
    if (!slot->active) {
        CreateFishModel(&slot->resources, kind);
        ResetMotionSequence(&slot->playback);
        StartModelMotionSequence(&slot->playback, &slot->resources.model, &slot->bank, initialMotion, NULL);
        slot->face.animation = NULL;
        slot->resources.model->Pose()->flags = 0;
        FinishResident(slot, GetFishRecord(index)->scale);
    }
}

static inline void StartResident(ResidentSlot* slot, s32 actor, const MotionStep* motion) {
    slot->id = actor;
    slot->variant = -1;
    ResetMotionSequence(&slot->playback);
    slot->SetChildStorage(&residentChildModels[actor]);
    StartModelMotionSequence(&slot->playback, &slot->resources.model, GetMotionSlots(), motion, &slot->face);
    slot->face.animation = slot->resources.animation;
    slot->resources.model->Pose()->flags = 0;
    FinishResident(slot, GetCharacterModelScale(actor));
}

ResidentSlot* LoadBaseResidentSlot(ResidentSlots* self, s32 actor) {
    MotionRequest request;
    ResidentSlot* slot = &self->residents[actor];
    if (!slot->active) {
        InitializeCharacterFace(&slot->face, actor);
        CreateCharacterModel(&slot->resources, actor, NULL);
        StartResident(slot, actor, SelectActorMotion(&request, actor, 0, 0, 0));
    }
    return slot;
}
}
