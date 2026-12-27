#include "game/ActorModel.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/ConsoleElement.h"

#ifdef AWL_HOST
#include "game/ModelPreview.h"

PreviewUpdate::~PreviewUpdate() {}

void ModelPreview::GetPosition(Point* point) {
    *point = position;
}

void ModelPreview::SetDepth(f32 value) {
    depth = value;
}

DrawTask* ModelPreview::FourthPass() {
    return &background;
}
#else
struct PreviewModel {
    PreviewModel();
    virtual void Release();
    s32 id;
    u8 data08[0x174];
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

extern "C" void SetLivestockEyeExpression(TextureSequence*, s32, s32);
extern "C" void SetCatFaceExpression(PairedTextures*, s32);

struct LargeAnimalModel : PreviewModel {
    LargeAnimalModel() {
        SetLivestockEyeExpression(&textures, 0, 11);
    }

    virtual void Release();
    TextureSequence textures;
    s32 mode;
};

struct SmallAnimalModel : PreviewModel {
    SmallAnimalModel() {
        SetCatFaceExpression(&textures, 11);
        id = 41;
    }

    virtual void Release();
    PairedTextures textures;
    s32 mode;
};

struct ModelPreview;

struct PreviewUpdate : UpdateTask {
    PreviewUpdate(ModelPreview* self) : owner(self) {}

    virtual ~PreviewUpdate();
    virtual s32 LateUpdate(u32);
    ModelPreview* owner;
};

PreviewUpdate::~PreviewUpdate() {}

template <int pass> struct PreviewDraw : DrawTask {
    PreviewDraw(ModelPreview* self) : owner(self) {}

    virtual s32 Draw(u32);
    ModelPreview* owner;
};

struct PreviewInstance {
    void* data;
    ActorModel* model;
};

struct ModelPreview : ConsoleElement {
    ModelPreview(f32);
    virtual ~ModelPreview();
    virtual bool Register(TaskManager*);
    virtual DrawTask* FourthPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    Point position;
    Vec rotation;
    PreviewUpdate update;
    PreviewDraw<0> background;
    PreviewDraw<1> draw;
    PreviewDraw<2> foreground;
    s32 id, kind, variant, data98;
    PreviewModel* actor;
    LargeAnimalModel* animal;
    SmallAnimalModel* pet;
    void* dataA8;
    void* dataAC;
    GplInstance* item;
    f32 depth, width, height, scale;
    f32 angle, radius;
    bool active, dataCD, visible;
};

#endif

struct ItemModel {
    ItemModel(s32 id) : info(itemTable) {
        info = &itemTable[id];
    }

    const ItemInfo* info;
};

extern "C" {
extern Point lbl_8034CDF8;
extern Vec lbl_80251500;
#ifdef AWL_HOST
void PlaceItemModel(GplInstance**, void*);
#else
void PlaceItemModel(GplInstance**, s32);
#endif
void SetItemSymbolModel(ItemModel*, GplInstance**);
void ClearModelPreview(ModelPreview*);
void CreateCharacterPreview(ModelPreview*, s32);
void LoadLargeAnimalPreview(ModelPreview*, s32);
void CreateLargeAnimalPreview(ModelPreview*, s32);
void CreateSmallAnimalPreview(ModelPreview*, s32);
PreviewInstance* GetPreviewActorRender(ModelPreview*);
void SetPreviewCharacterExpression(ModelPreview*, s32);
void SetPreviewAnimalTextureFrame(ModelPreview*, s32);
void SetPreviewPetTextureFrame(ModelPreview*, s32);

f32 GetCharacterModelScale(s32);
f32 GetCharacterModelHeight(s32);
f32 GetCharacterPreviewScale(s32);
void LoadDogModel(s32);
void LoadDogPalettes(s32);
void LoadCatPalettes(s32);
void InitializeActorDisplay(PreviewModel*, s32, s32);
void LoadDogModelSlot(LargeAnimalModel*, s32, s32);
void LoadCatModelSlot(SmallAnimalModel*, s32);
}

ModelPreview::ModelPreview(f32 z)
    : position(lbl_8034CDF8), rotation(lbl_80251500), update(this), background(this), draw(this),
      foreground(this), id(0), kind(6), variant(6), actor(NULL), animal(NULL), pet(NULL),
#ifdef AWL_HOST
      groundResource(NULL), ground(NULL), item(NULL), depth(z), width(1.0f), height(1.55f), scale(1.0f),
#else
      dataA8(NULL), dataAC(NULL), item(NULL), depth(z), width(1.0f), height(1.55f), scale(1.0f),
#endif
      angle(0.5270894f), radius(40.0f), active(false), visible(false) {
    PlaceItemModel(&item, 0);
}

ModelPreview::~ModelPreview() {
    ClearModelPreview(this);
    ReleaseDisplayObject(&item);
}

extern "C" {
void SetModelPreviewRotation(ModelPreview* self, f32 x, f32 y, f32 z) {
    Vec rotation = {0.0f, 0.0f, 0.0f};
    rotation.x = x;
    rotation.y = y;
    rotation.z = z;
    self->rotation.x = rotation.x;
    self->rotation.y = rotation.y;
    self->rotation.z = rotation.z;
}

void RotateModelPreviewY(ModelPreview* self, f32 delta) {
    self->rotation.y += delta;
    if (self->rotation.y >= 6.2831855f) {
        self->rotation.y -= 6.2831855f;
    }
    if (self->rotation.y <= -6.2831855f) {
        self->rotation.y += 6.2831855f;
    }
}

void SetItemModelPreview(ModelPreview* self, s32 id) {
    ClearModelPreview(self);
    self->id = id;
    self->kind = 0;
    self->variant = 0;
    self->active = false;
    self->width = 1.0f;
    self->height = 1.0f;
    self->scale = 1.0f;
    ItemModel item(id);
    SetItemSymbolModel(&item, &self->item);
}

void SetActorModelPreview(ModelPreview* self, s32 id) {
    if (id >= 0 && id < 39) {
        CreateCharacterPreview(self, id);
    } else if (id >= 49 && id <= 56) {
        LoadLargeAnimalPreview(self, id);
    } else if (id >= 57 && id <= 64) {
        LoadLargeAnimalPreview(self, id);
    } else {
        switch (id) {
        case 39:
        case 40:
            CreateLargeAnimalPreview(self, id);
            break;
        case 41:
        case 42:
        case 43:
            CreateSmallAnimalPreview(self, id);
            break;
        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
            CreateCharacterPreview(self, id);
            break;
        }
    }
}

static inline void SetDimensions(ModelPreview* self, s32 id) {
    self->width = GetCharacterModelScale(id);
    self->height = GetCharacterModelHeight(id);
    self->scale = GetCharacterPreviewScale(id);
}

static inline void ClearPose(ModelPreview* self) {
    GetPreviewActorRender(self)->model->Pose()->flags = 0;
}

void CreateCharacterPreview(ModelPreview* self, s32 id) {
    ClearModelPreview(self);
    self->id = id;
    self->kind = 1;
    self->variant = 1;
    self->active = false;
    SetDimensions(self, id);
    self->actor = new ("ConsoleCommon.cpp", 3161) PreviewModel;
    InitializeActorDisplay(self->actor, id, -1);
    ClearPose(self);
    SetPreviewCharacterExpression(self, 0);
}

void CreateLargeAnimalPreview(ModelPreview* self, s32 id) {
    ClearModelPreview(self);
    self->id = id;
    self->kind = 3;
    self->variant = 4;
    self->active = false;
    LoadDogModel(id);
    LoadDogPalettes(id);
    self->animal = new ("ConsoleCommon.cpp", 3243) LargeAnimalModel;
    LoadDogModelSlot(self->animal, id, -1);
    SetDimensions(self, id);
    ClearPose(self);
    SetPreviewAnimalTextureFrame(self, 0);
}

void CreateSmallAnimalPreview(ModelPreview* self, s32 id) {
    ClearModelPreview(self);
    self->id = id;
    self->kind = 4;
    self->variant = 4;
    self->active = false;
    if (id != 43) {
        LoadCatPalettes(id);
    }
    self->pet = new ("ConsoleCommon.cpp", 3274) SmallAnimalModel;
    LoadCatModelSlot(self->pet, id);
    SetDimensions(self, id);
    ClearPose(self);
    SetPreviewPetTextureFrame(self, 0);
}
}
