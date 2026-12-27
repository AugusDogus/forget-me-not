#include "game/ActorModel.h"
#include "game/CharacterProfile.h"
#include "game/Memory.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/ModelPreview.h"
#include "game/SaveGame.h"
#else
struct Point {
    f32 x, y;
};

struct ConsoleElement {
    u8 state[4];
    virtual void SetPosition(const Point*) = 0;
    virtual void GetPosition(Point*) = 0;
    virtual void SetDepth(f32) = 0;
};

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

extern "C" void SetLivestockEyeExpression(TextureSequence*, s32, s32);

struct LargeAnimalModel : PreviewModel {
    // The typed storage local keeps allocation separate from constructor inlining.
    static void* operator new(size_t size, const char* file, s32 line) {
        LargeAnimalModel* storage =
            static_cast<LargeAnimalModel*>(::operator new(size, file, line));
        return storage;
    }

    LargeAnimalModel() {
        SetLivestockEyeExpression(&textures, 0, 11);
    }

    virtual void Release();
    TextureSequence textures;
    s32 mode;
};

struct SmallAnimalModel;

struct ModelPreview;

struct PreviewUpdate : UpdateTask {
    PreviewUpdate(ModelPreview* self) : owner(self) {}

    virtual s32 LateUpdate(u32);
    ModelPreview* owner;
};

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

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
void ClearModelPreview(ModelPreview*);
PreviewInstance* GetPreviewActorRender(ModelPreview*);
void SetPreviewAnimalTextureFrame(ModelPreview*, s32);

f32 GetCharacterModelScale(s32);
f32 GetCharacterModelHeight(s32);
f32 GetCharacterPreviewScale(s32);
f32 GetPoultryModelScale(s32);
f32 GetPoultryModelHeight(s32);
f32 GetPoultryPreviewScale(s32);
f32 GetLivestockModelScale(s32);
f32 GetLivestockModelHeight(s32);
f32 GetLivestockPreviewScale(s32);
void LoadBirdModelSlot(LargeAnimalModel*, s32);
void LoadLivestockModelSlot(LargeAnimalModel*, s32, s32, s32);
void LoadDogModelSlot(LargeAnimalModel*, s32, s32);
#ifndef AWL_HOST
ProfileRecord* FindAnimalRecord(void*, s32);
#endif
}

static inline void SetDimensions(ModelPreview* self, s32 id) {
    self->width = GetCharacterModelScale(id);
    self->height = GetCharacterModelHeight(id);
    self->scale = GetCharacterPreviewScale(id);
}

static inline void ClearPose(ModelPreview* self) {
    GetPreviewActorRender(self)->model->Pose()->flags = 0;
}

extern "C" void LoadLargeAnimalPreview(ModelPreview* self, s32 id) {
#ifdef AWL_HOST
    AnimalRecord* animal = FindAnimalRecord(&gSaveGame->animals, id);
#else
    ProfileRecord* animal = FindAnimalRecord(gSaveGame + 0x27E60, id);
#endif
    if (!animal && id >= 49 && id <= 64) {
        return;
    }
    ClearModelPreview(self);
    self->id = id;
    self->kind = 2;
    self->active = false;
    self->animal = new ("ConsoleCommon.cpp", 3186) LargeAnimalModel;
    if (animal) {
        s32 kind = animal->kind;
#ifdef AWL_HOST
        s32 variant = animal->variant;
#else
        s32 variant = animal->subtype;
#endif
        if (kind == 29) {
            LoadBirdModelSlot(self->animal, variant);
            self->variant = 3;
            self->width = GetPoultryModelScale(variant);
            self->height = GetPoultryModelHeight(variant);
            self->scale = GetPoultryPreviewScale(variant);
        } else {
            LoadLivestockModelSlot(self->animal, id, kind, 2);
            self->variant = 2;
            self->width = GetLivestockModelScale(kind);
            self->height = GetLivestockModelHeight(kind);
            self->scale = GetLivestockPreviewScale(kind);
        }
    } else {
        LoadDogModelSlot(self->animal, id, -1);
        self->variant = 2;
        SetDimensions(self, id);
    }
    ClearPose(self);
    SetPreviewAnimalTextureFrame(self, 0);
}
