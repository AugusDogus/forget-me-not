#include "game/Task.h"
#include "dolphin/mtx.h"
#include "game/ResidentChildModel.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
#include <new>

extern "C" {
void SetLivestockEyeExpression(ResidentExpression*, s32, s32);
void SetCatFaceExpression(ResidentExpressions*, s32);
void FreeAnimalModelStorage(ResidentSlots*);
void ReleaseResidentModelVariants(ResidentSlots*);
s32 BeginResidentModelUpdate(ResidentSlots*);
MotionSequence* ConstructMotionSequence(MotionSequence*);
void ReleaseMotionModels(MotionSequence*);
void InitializeActorDisplay(ResidentSlot*, s32, s32);

ResidentSlot* ConstructCharacterModelSlot(ResidentSlot* slot) {
    return new (slot) ResidentSlot;
}
}

ResidentExpression::ResidentExpression() : frame(0), textures(NULL) {
    SetLivestockEyeExpression(this, 0, 11);
}

ResidentExpressions::ResidentExpressions() : frame(0), textures(NULL), character(41) {
    SetCatFaceExpression(this, 11);
}

ResidentSlot::ResidentSlot()
    : id(-1), variant(-1), active(false), resources(), locked(false), submit(true),
      testOcclusion(true), alternateDraw(true) {
    resources.draw.character = &resources;
    ConstructMotionSequence(&playback);
}

ResidentSlot::~ResidentSlot() {
    ReleaseMotionModels(&playback);
}

ResidentSlots::ResidentSlots()
    : Singleton<ResidentSlots, &gResidentManager>(this), extras(), catStorage(NULL),
      extraStorage(), dogStorage(NULL), pools(), allocated(false) {}

ResidentSlots::~ResidentSlots() {
    FreeAnimalModelStorage(this);
    ReleaseResidentModelVariants(this);
}

s32 ResidentSlots::BeginUpdate(u32) {
    return BeginResidentModelUpdate(this);
}

typedef ResidentSlot CharacterModel;
typedef ResidentSlots CharacterModels;
#else
struct ResidentManager;
struct ResidentPool;
struct ResidentExpression;
struct ResidentExpressions;

extern "C" {
extern ResidentManager* gResidentManager;
void SetLivestockEyeExpression(ResidentExpression*, s32, s32);
void SetCatFaceExpression(ResidentExpressions*, s32);
void FreeAnimalModelStorage(ResidentManager*);
void ReleaseResidentModelVariants(ResidentManager*);
void ReleaseRingBufferStorage(ResidentPool*);
}

struct ResidentPool {
    u8 state[0x20];
    ResidentPool();

    virtual ~ResidentPool() {
        ReleaseRingBufferStorage(this);
    }
};

struct ResidentTrack {
    ResidentTrack() : sequence(NULL), time(0.0f), rate(1.0f) {}

    void* sequence;
    u32 field04;
    f32 time;
    f32 rate;
};

struct ResidentExpression {
    ResidentExpression() {
        SetLivestockEyeExpression(this, 0, 11);
    }

    s32 index;
    void* table;
    ResidentTrack eyes;
};

struct ResidentExpressions {
    ResidentExpressions() : id(41) {
        SetCatFaceExpression(this, 11);
    }

    s32 index;
    void* table;
    s32 id;
    ResidentTrack eyes, mouth;
};

struct ResidentAnimation {
    ResidentAnimation();
    ~ResidentAnimation();
    u8 data[0xCC];
};

struct ResidentLink {
    ResidentLink();
    ~ResidentLink();
    u8 data[0x1C];
};

struct ResidentDraw : DrawTask {
    virtual s32 Draw(u32 events);
    u32 field18;
};

struct ResidentModel {
    u8 resources[0x28];
    ResidentDraw draw;
};

struct ResidentFeatures {
    ResidentFeatures() : index(-1), animation(NULL), variant(-1), enabled(false) {}

    u32 field00[2];
    s32 index;
    void* animation;
    s32 variant;
    ResidentTrack eyes, mouth;
    bool enabled;
};

struct Resident {
    Resident()
        : id(-1), variant(-1), active(false), locked(false), submit(true), testOcclusion(true),
          alternateDraw(true) {}

    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    s32 id, variant;
    bool active;
    ResidentModel model;
    ResidentAnimation playback;
    ResidentChildModelStorage* childStorage;
    ResidentFeatures face;
    bool locked, submit, testOcclusion, alternateDraw;
    ResidentLink link;
};

struct SmallResident : Resident {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    ResidentExpression expression;
    void* storage;
};

struct LargeResident : Resident {
    LargeResident() {
        id = 41;
    }

    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    ResidentExpressions expressions;
    void* storage;
};

struct ResidentMask : BitMask<3> {
    ResidentMask() {
        Clear();
    }
};

struct ResidentManager : Singleton<ResidentManager, &gResidentManager>, Task {
    ResidentManager();
    virtual ~ResidentManager();
    virtual s32 BeginUpdate(u32 events);

    Resident residents[39];
    Resident extra[2];
    SmallResident small[27];
    SmallResident guest;
    LargeResident primary;
    LargeResident* others[2];
    void* primaryStorage;
    void* extraStorage[2];
    void* guestStorage;
    ResidentPool smallPool;
    ResidentPool guestPool;
    bool allocated;
    ResidentMask used;
};

ResidentManager::ResidentManager()
    : Singleton<ResidentManager, &gResidentManager>(this), primaryStorage(NULL), guestStorage(NULL),
      allocated(false) {
    for (s32 i = 0; i < 2; ++i)
        others[i] = NULL;
    for (s32 j = 0; j < 2; ++j)
        extraStorage[j] = NULL;
    used.Clear();
}

ResidentManager::~ResidentManager() {
    FreeAnimalModelStorage(this);
    ReleaseResidentModelVariants(this);
}

struct CharacterClips {
    CharacterClips() : kind(29) {}

    u8 field00[0xC];
    s32 kind;
    u8 field10[0x10];
};

struct CharacterAssets {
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

struct CharacterPlayback {
    u8 state[0xCC];
    ResidentChildModelStorage* childStorage;
};

struct CharacterFace {
    s32 eyes;
    s32 mouth;
    s32 expression;
    void* animation;
    s32 character;
    u8 state[0x24];
};

extern "C" {
AnimationBank* GetMotionSlots();
s32 SelectActorMotion(CharacterClips*, s32, s32, s32, s32);
s32 GetVariantMotionEntry(CharacterClips*, s32, s32);
void CreateCharacterModel(CharacterAssets*, s32, void*);
void CreateAlternateCharacterModel(CharacterAssets*, s32);
f32 GetCharacterModelScale(s32);
void InitializeCharacterFace(CharacterFace*, s32);
void ResetMotionSequence(CharacterPlayback*);
void StartModelMotionSequence(CharacterPlayback*, ActorModel**, AnimationBank*, s32, CharacterFace*);
}

struct CharacterModel {
    virtual void Release();
    s32 id;
    s32 variant;
    bool active;
    CharacterAssets assets;
    CharacterPlayback playback;
    CharacterFace face;
    u8 field15C[0x20];

    bool Active() const {
        return active;
    }

    void Load(s32 character, s32 alternate) {
        CharacterClips clips;
        Load(character, alternate, clips);
    }

    void Load(s32 character, s32 alternate, CharacterClips& clips) {
        if (Active()) {
            return;
        }
        InitializeCharacterFace(&face, character);
        s32 clip;
        if (alternate != -1) {
            CreateAlternateCharacterModel(&assets, alternate);
            clip = GetVariantMotionEntry(&clips, alternate, 0);
            id = character;
            variant = alternate;
        } else {
            CreateCharacterModel(&assets, character, NULL);
            clip = SelectActorMotion(&clips, character, 0, 0, 0);
            id = character;
            variant = -1;
        }
        ResetMotionSequence(&playback);
        playback.childStorage = &residentChildModels[character];
        StartModelMotionSequence(&playback, &assets.model, GetMotionSlots(), clip, &face);
        face.animation = assets.animation;
        assets.model->Pose()->flags = 0;
        f32 scale = GetCharacterModelScale(character);
        assets.model->Pose()->SetScale(scale, scale, scale);
        active = true;
    }
};

struct CharacterModels {
    u8 field00[0x4C];
    CharacterModel residents[39];
    CharacterModel variants[2];
};

#endif

extern "C" CharacterModel* AcquireResidentModelSlot(CharacterModels* self, s32 id, s32 variant) {
    if (variant == -1) {
        CharacterModel* slot = &self->residents[id];
#ifdef AWL_HOST
        InitializeActorDisplay(slot, id, -1);
#else
        slot->Load(id, -1);
#endif
        return slot;
    }
    for (u32 i = 0; i < 2; ++i) {
        CharacterModel* slot = &self->variants[i];
        if (!slot->active) {
#ifdef AWL_HOST
            InitializeActorDisplay(slot, id, variant);
#else
            CharacterClips clips;
            slot->Load(id, variant, clips);
#endif
            return slot;
        }
    }
    return NULL;
}
