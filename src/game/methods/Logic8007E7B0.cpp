#include "game/Task.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
typedef LargeResidentSlot SmallAnimalModel;
typedef ResidentSlots PetModels;

extern "C" {
u32 GetCatModelBytes();
u32 GetModelBufferOverhead();
}
#else
struct CharacterDrawTask : DrawTask {
    virtual s32 Draw(u32);
    void* owner;
};

struct CharacterInstance {
    u8 field00[0x28];
    CharacterDrawTask task;
};

struct CharacterMotion {
    CharacterMotion();
    ~CharacterMotion();
    u8 field00[0xD8];
};

struct CharacterLink {
    CharacterLink();
    ~CharacterLink();
    u8 field00[0x1C];
};

struct TextureAnimation {
    TextureAnimation() : frame(0), time(0.0f), speed(1.0f) {}

    s32 frame;
    s32 count;
    f32 time, speed;
};

struct TextureSequence {
    s32 frame;
    const s32* textures;
    TextureAnimation animation;
};

struct PairedTextures {
    PairedTextures() : character(41) {}

    s32 frame;
    const s32* textures;
    s32 character;
    TextureAnimation first, second;
};

extern "C" {
void SetLivestockEyeExpression(TextureSequence*, s32, s32);
void SetCatFaceExpression(PairedTextures*, s32);
u32 GetCatModelBytes();
u32 GetModelBufferOverhead();
}

struct CharacterResource {
    CharacterResource()
        : id(-1), variant(-1), active(false), field12C(-1), field130(0), field134(-1),
          field158(false), field15C(false), field15D(true), field15E(true), field15F(true) {}

    ~CharacterResource();

    virtual void Release();
    virtual void Update();
    virtual void Draw();

    s32 id;
    s32 variant;
    bool active;
    CharacterInstance instance;
    CharacterMotion motion;
    s32 field12C;
    s32 field130;
    s32 field134;
    TextureAnimation first, second;
    bool field158;
    u8 field159[3];
    bool field15C, field15D, field15E, field15F;
    CharacterLink link;
};

CharacterResource::~CharacterResource() {}

struct LargeAnimalModel : CharacterResource {
    LargeAnimalModel();
    ~LargeAnimalModel();

    virtual void Release();
    virtual void Update();
    virtual void Draw();
    TextureSequence textures;
    s32 mode;
};

LargeAnimalModel::~LargeAnimalModel() {}

LargeAnimalModel::LargeAnimalModel() {
    SetLivestockEyeExpression(&textures, 0, 11);
}

struct SmallAnimalModel : CharacterResource {
    SmallAnimalModel() {
        SetCatFaceExpression(&textures, 11);
        id = 41;
    }

    virtual void Release();
    virtual void Update();
    virtual void Draw();
    PairedTextures textures;
    s32 mode;
};

struct PetModels {
    u8 field00[0x6B74];
    SmallAnimalModel* extras[2];
    u8* buffer;
    u8* extraStorage[2];
};
#endif

extern "C" {
void AllocateExtraCatModels(PetModels* self) {
    for (u32 i = 0; i < 2; ++i) {
        self->extraStorage[i] = new ("CharData.cpp", 1203) u8[GetCatModelBytes() + GetModelBufferOverhead()];
    }
    for (u32 i = 0; i < 2; ++i) {
        self->extras[i] = new ("CharData.cpp", 1208) SmallAnimalModel;
    }
}

void FreeExtraCatModels(PetModels* self) {
    for (u32 i = 0; i < 2; ++i) {
        delete[] self->extraStorage[i];
        self->extraStorage[i] = NULL;
    }
    for (u32 i = 0; i < 2; ++i) {
        delete self->extras[i];
        self->extras[i] = NULL;
    }
}
}
