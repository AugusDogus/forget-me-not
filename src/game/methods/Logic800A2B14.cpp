#include "game/CropGraphic.h"
#include "game/CropModels.h"
#include "game/RareEffect.h"
#include "game/Storage.h"
#include "game/Texture.h"

extern "C" {
// These callers pass a section index even though the first-object adapters ignore it.
void SetActorModelFirstObject(ActorModel*, GplInstance*, u32);
void ClearActorModelFirstObject(ActorModel*, u32);
void* GetFarmWorkModelStorage(void*, int);
void* GetFarmWorkDisplayStorage(void*, int, int);
void ReleaseFarmWorkVertexBuffer(void*, void**);
s32 GetCropLayerTextureIndex(const CropItem*, u32);
CropItemShort GetCropSpecies(const CropItem*);
#ifdef AWL_HOST
s32 AdjustTreeFruitJoint(u32, Mtx, CropGraphic*);

static void ApplyFruitJoint(u32 joint, Mtx matrix, void* context) {
    AdjustTreeFruitJoint(joint, matrix, static_cast<CropGraphic*>(context));
}
#else
void AdjustTreeFruitJoint(u32, Mtx, void*);
#endif
Quantity GetFruitMaskEntry(PackedArray*, u32);
extern const s8 lbl_8034A804[4];
extern const s8 lbl_8034A808[4];
}

// The temporary mask has its own constructor and namespace-qualified vtables.
namespace CropGrowth {
struct FruitArray : PackedArray {
    u8 storage[8];

    FruitArray() : PackedArray(2, sizeof(storage), storage, 0) {}
};

struct FruitValues : FruitArray {
    FruitValues() {
        Clear();
    }
};

struct FruitMask : FruitValues {
    FruitMask() {
        for (int i = 0; i < 32; ++i) {
            GetFruitMaskEntry(this, i) = 0;
        }
    }

    virtual ~FruitMask() {}
};
} // namespace CropGrowth

inline void CropGraphic::SetPose(f32 scale) {
    f32 angle = yaw;
    AnimationPose* pose = model->Pose();
    pose->flags = 0;
    pose->SetScale(scale, scale, scale);
    pose->SetEuler(0, angle, 0);
    pose->SetTranslation(position.x, position.y, position.z);
}

inline void CropGraphic::BuildTree(TreeModels& trees, int index, int growth, f32 scale) {
    CreateModel(&model, trees.trees[index], 0, GetFarmWorkModelStorage(memory, 1));
    PlaceDisplayObjectWithTextures(&object, trees.treeGeometry[index], 0, 2,
                                   GetFarmWorkDisplayStorage(memory, 1, 0));
#ifdef AWL_HOST
    model->SetCallback(ApplyFruitJoint, this);
#else
    model->SetCallback(AdjustTreeFruitJoint, this);
#endif
    int texture;
    switch (growth) {
    case 1:
        texture = 14;
        break;
    default:
        texture = crop.Variant();
        break;
    }
    object->SetTexture(0, trees.treePalettes[0]->Entry(static_cast<u16>(texture)));
    SetActorModelFirstObject(model, object, 0);
    SetPose(scale);
}

inline void CropGraphic::SetTree(int growth, int index) {
    stage = growth;
    TreeModels& trees = models->treeModels;
    if (growth == 1) {
        BuildTree(trees, 0, growth, 1.0f);
    } else {
        f32 scale = growth == 2 ? 0.5f : growth == 3 ? 0.7f : 1.0f;
        BuildTree(trees, index, growth, scale);
        (this->*handlers->setSeason)(season);
        (this->*handlers->setLayers)(layers);
        (this->*handlers->setFruit)(fruit);
    }
    ReleaseFarmWorkVertexBuffer(memory, &storage);
}

inline bool CropGraphic::LayersEmpty(const PackedArray& values) const {
    for (int i = 0; i < 10; ++i) {
        if (values.Get(i)) {
            return false;
        }
    }
    return true;
}

inline void CropGraphic::UpdateLayers(const PackedArray& values, CropModel* source) {
    if (!LayersEmpty(values)) {
        {
            CropGrowth::FruitMask empty;
            (this->*handlers->setFruit)(empty);
        }
        PlaceDisplayObjectWithTextures(layerObjects, source->alternate, 0, 2,
                                       GetFarmWorkDisplayStorage(memory, 0, 0));
        const CropItem* item = &crop;
        int current = stage;
        u8 variant = 0;
        if (current == 7 || current == 6) {
            variant = 1;
        }
        u16 texture = GetCropLayerTextureIndex(item, variant);
        layerObjects[0]->SetTexture(0, source->alternatePalette->Entry(texture));
        SetActorModelFirstObject(model, layerObjects[0], 1);
    } else {
        ClearActorModelFirstObject(model, 1);
    }
    layers.Copy(values);
}

inline int CropGraphic::TextureIndex(const CropItem& item, int condition, int growth) const {
    if (condition == 1) {
        return 6;
    }
    if (condition == 2) {
        return 7;
    }
    if (condition == 3) {
        return 8;
    }
    if (condition == 4) {
        return 9;
    }
    u8 early = 1;
    if (!static_cast<u8>(static_cast<u32>(growth - 1) <= 1)) {
        early = 0;
    }
    if (early) {
        return lbl_8034A804[item.Quality()];
    }
    return lbl_8034A808[item.Quality()];
}

inline int CropGraphic::CurrentFruitState() const {
    int result = 2;
    for (int i = 0; i < 32; ++i) {
        if (result != static_cast<int>(fruit.Get(i))) {
            result = fruit.Get(i);
        }
    }
    return result;
}

inline void CropGraphic::SetCropModel(int growth, int index, CropModel* source) {
    if (animation != index) {
        stage = growth;
        animation = index;
        stopped = false;
        CreateModel(&model, source->skeleton, source->geometry, GetFarmWorkModelStorage(memory, 0));
        model->SetAnimation(source->animation, 0, index, 0.0f);
        vertices = source->poses[index];
        SetPose(1.0f);
    }
}

inline void CropGraphic::SetCropTexture(CropModel* source) {
    u16 texture = TextureIndex(crop, state, stage);
    model->SetTexture(0, source->palette->Entry(texture));
    ClearActorModelFirstObject(model, 1);
    if (!LayersEmpty(layers)) {
        (this->*handlers->setLayers)(layers);
    }
    if (CurrentFruitState() != 0) {
        (this->*handlers->setFruit)(fruit);
    }
    if (effect) {
        int mode = CurrentFruitState();
        int quality = crop.Quality();
        effect->Configure(GetCropSpecies(&crop), quality, stage, mode);
    }
    ReleaseFarmWorkVertexBuffer(memory, &storage);
}

extern "C" {
void SetTreeBGrowthStage(CropGraphic* self, int stage) {
    self->SetTree(stage, 2);
}

void SetTreeAGrowthStage(CropGraphic* self, int stage) {
    self->SetTree(stage, 1);
}

void UpdateCropGraphicLayers(CropGraphic* self, const PackedArray& values, CropModel* source) {
    self->UpdateLayers(values, source);
}

void SetCropGraphicCondition(CropGraphic* self, int condition, CropModel* source) {
    u16 texture = self->TextureIndex(self->crop, condition, self->stage);
    self->model->SetTexture(0, source->palette->Entry(texture));
    self->UpdateLayers(self->layers, source);
    self->state = condition;
}

void SetRootCropModelStage(CropGraphic* self, int stage, int index, CropModel* source) {
    self->SetCropModel(stage, index, source);
    self->SetCropTexture(source);
}

void SetFoliageCropModelStage(CropGraphic* self, int stage, int index, CropModel* source) {
    self->SetCropModel(stage, index, source);
    self->SetCropTexture(source);
}

void SetCropGraphicItem(CropGraphic* self, const CropItem& crop, CropModel* source) {
    u16 texture = self->TextureIndex(crop, self->state, self->stage);
    self->model->SetTexture(0, source->palette->Entry(texture));
    self->crop = crop;
}
}
