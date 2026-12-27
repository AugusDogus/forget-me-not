#include "game/DisplayObject.h"
#include "game/DisplayList.h"
#include "game/Memory.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXTransform.h"
#include "dolphin/os.h"
#ifdef AWL_HOST
#include "sdk/gx_between.h"
#endif

extern "C" {
void* memcpy(void* dest, const void* source, size_t size);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void ConfigureDisplayLightChannels(bool lit, bool vertexColors);
int GetSpecularLightMask();
void ApplySpecularLighting(u8 slot, f32 amount);
}

struct MaterialBinding {
    bool dirty;
    MaterialHook* hook;
    DisplayList* list;
    MaterialCallback callback;
    u32 field10;
};

static Mtx matrices[2];
static MaterialState material;
static MaterialBinding binding;
static MaterialCallback defaultMaterial;
static StageCallback stageCallback;
static bool texturesEnabled;
static GplInstance* currentInstance;
static u8* displayVertices;
static bool rendering;

void CreateDisplayObject(GplInstance** out, GplResource* resource, u16 index, const char* name) {
    // The original expects a valid index or a name present in this palette.
    u16 id = index;
    if (name) {
        for (id = 0; id < resource->palette->count; ++id) {
            if (CompareDisplayNames(resource->palette->entries[id].name, name) == 0) {
                break;
            }
        }
    }
    DisplayArena arena;
    arena.Init(DisplayAlloc(DisplayObjectSize(), "DOCreate0"));
    *out = static_cast<GplInstance*>(arena.Allocate(sizeof(GplInstance)));
    (*out)->Initialize(resource, id);
    (*out)->textures = 0;
    (*out)->textureCount = 0;
    (*out)->flags = 0;
    (*out)->flags |= GplInstance::OwnInstance;
}

void ReleaseDisplayObject(GplInstance** out) {
    if (*out) {
        (*out)->ReleaseVertices();
        if ((*out)->flags & GplInstance::OwnInstance) {
            DisplayFree(*out);
        }
        *out = 0;
    }
}

u32 DisplayObjectSize() {
    return sizeof(GplInstance);
}

u32 DisplayObjectSize(u32 count) {
    return sizeof(GplInstance) + count * sizeof(TextureOverride);
}

void GplInstance::SetVertices(void* data) {
    vertices = data;
}

bool IsEmpty(GplInstance* object) {
    return !object || !object->section;
}

static inline void InitializeObject(GplInstance* object, GplSection* section, SectionModifiers* mods) {
    object->section = section;
    object->vertices = 0;
    PSMTXIdentity(object->transform);
    object->visible = true;
    object->overrideColor = false;
    object->modifiers = mods;
}

void GplInstance::Initialize(GplResource* resource, u16 index) {
    GplSection* section;
    SectionModifiers* mods;
    if (!resource) {
        section = 0;
        mods = 0;
    } else {
        section = resource->palette->entries[index].section;
        mods = &resource->modifiers->sections[index];
    }
    InitializeObject(this, section, mods);
}

void GplInstance::Initialize() {
    InitializeObject(this, 0, 0);
}

MtxPtr GplInstance::Matrix() {
    return transform;
}

void GplInstance::Hide() {
    visible = false;
}

void GplInstance::Show() {
    visible = true;
}

void GplInstance::SetMatrix(const Mtx matrix) {
    PSMTXCopy(matrix, transform);
}

void GplInstance::SetTexture(u32 slot, TextureEntry* texture) {
    for (u32 i = 0; i < modifiers->count; ++i) {
        GplCommand* command = modifiers->items[i].command;
        if (command->type == 1 && command->slot == slot) {
            TextureOverride* item = FindSlot(slot);
            if (item) {
                item->slot = slot;
                item->texture = texture;
            }
        }
    }
}

void GplInstance::SetColor(const GXColor& value) {
    overrideColor = true;
    color.r = value.r;
    color.g = value.g;
    color.b = value.b;
    color.a = value.a;
}

void GplInstance::ClearColor() {
    overrideColor = false;
}

void EnableTextures(bool enabled) {
    texturesEnabled = enabled;
}

void SetMaterialCallback(MaterialCallback callback) {
    if (!rendering) {
        defaultMaterial = callback;
    } else if (!callback) {
        binding.callback = defaultMaterial;
    } else {
        binding.callback = callback;
    }
}

void SetStageCallback(StageCallback callback) {
    stageCallback = callback;
}

void SetDisplayMatrix(u32 index, const Mtx matrix) {
    PSMTXCopy(matrix, matrices[index]);
}

MtxPtr GetDisplayMatrix(u32 index) {
    return matrices[index];
}

void InitializeDisplay() {
    defaultMaterial = 0;
    stageCallback = 0;
    texturesEnabled = true;
    displayVertices = 0;
    rendering = false;
}

static inline void CallList(DisplayList* list) {
    if (list->words && list->length) {
        GXCallDisplayList(list->words, list->length);
    }
}

static inline void SelectVertexColors(GplInstance* object, bool& enabled) {
    enabled = true;
    if (object->overrideColor) {
        enabled = false;
    } else if (object->section->colors && object->section->colors->count == 1) {
        enabled = false;
    }
}

static inline void SetObjectColor(GplInstance* object) {
    if (object->overrideColor) {
        GXSetChanMatColor(GX_COLOR0A0, object->color);
    }
}

static inline void CommitMaterial() {
    if (binding.dirty) {
        binding.dirty = false;
        if (binding.callback) {
            binding.callback(GetMaterial());
        } else {
            CallList(binding.list);
        }
    }
}

static inline void FinishMaterial() {
    if (GetMaterial()->enabled) {
        ApplySpecularLighting(0, 0.0f);
    }
    RestoreTexCoordScales();
}

void RenderObject(GplInstance* object) {
    GplModifier* modifier;
    if (IsEmpty(object)) {
        return;
    }
    if (!object->visible) {
        return;
    }

    rendering = true;
    ResetMaterial();
    ResetTexCoordScales();
    PSMTXCopy(object->transform, matrices[0]);
    Mtx modelView;
    PSMTXConcat(matrices[1], object->transform, modelView);
    GXLoadPosMtxImm(modelView, GX_PNMTX0);
#ifdef AWL_HOST
    const bool interpolate = awl::gx::between::model(object, object->section, matrices[1], object->transform);
#endif
    GXSetCurrentMtx(GX_PNMTX0);

    bool vertexColors;
    SelectVertexColors(object, vertexColors);
    if (object->section->normals && object->section->colors) {
        GXLoadNrmMtxImm(modelView, GX_PNMTX0);
#ifdef AWL_HOST
        awl::gx::between::normal();
#endif
        ConfigureDisplayLightChannels(true, vertexColors);
    } else {
        ConfigureDisplayLightChannels(false, vertexColors);
    }
    CallList(&object->modifiers->setup);
    // Skinned vertices interleave a signed XYZ position and a normal.
    u8* vertices = DisplayVertices();
#ifdef AWL_HOST
    // The player deforms the palette in place. Rebind its interleaved array
    // in the FIFO so the halfway pose can leave the setup display list alone.
    if (interpolate && !vertices && object->section->positions->components == 6) {
        vertices = static_cast<u8*>(object->section->positions->data);
    }
#endif
    if (vertices) {
#ifdef AWL_HOST
        const u32 bytes = object->section->positions->count * 12;
        AWLGXSetArray(GX_VA_POS, vertices, bytes, 12);
        AWLGXSetArray(GX_VA_NRM, vertices + 6, bytes > 6 ? bytes - 6 : 0, 12);
        awl::gx::between::skin(vertices, object->section->positions->count);
#else
        GXSetArray(GX_VA_POS, vertices, 12);
        GXSetArray(GX_VA_NRM, vertices + 6, 12);
#endif
    }
    SetObjectColor(object);
    for (u32 i = 0; i < object->modifiers->count; ++i) {
        modifier = &object->modifiers->items[i];
        ApplyModifier(modifier, object);
        if (modifier->command->data) {
            // State changes accumulate until a command actually draws.
            CommitMaterial();
            GXCallDisplayList(modifier->command->data, modifier->command->length);
        }
    }
    FinishMaterial();
    SetMaterialHook(0);
    rendering = false;
}

void GplInstance::Draw(MtxPtr view, int, ...) {
    PSMTXCopy(view, matrices[1]);
    RenderObject(this);
}

static inline void ClearBinding() {
    binding.dirty = false;
    binding.hook = 0;
    binding.callback = defaultMaterial;
    material.mode = 0;
    material.enabled = false;
}

MaterialState* GetMaterial() {
    return &material;
}

// Configure the section once, then replay its geometry for each transform.
void BeginInstances(GplInstance* object) {
    ClearBinding();
    ResetTexCoordScales();
    GXSetCurrentMtx(GX_PNMTX0);
    bool vertexColors;
    SelectVertexColors(object, vertexColors);
    if (object->section->normals && object->section->colors) {
        ConfigureDisplayLightChannels(true, vertexColors);
    } else {
        ConfigureDisplayLightChannels(false, vertexColors);
    }
    CallList(&object->modifiers->setup);
    SetObjectColor(object);
    for (u32 i = 0; i < object->modifiers->count; ++i) {
        GplModifier* modifier = &object->modifiers->items[i];
        ApplyModifier(modifier, object);
        if (modifier->command->data) {
            CommitMaterial();
        }
    }
    currentInstance = object;
}

void ApplyModifier(GplModifier* modifier, GplInstance* object) {
    GplCommand* command = modifier->command;
    switch (command->type) {
    case 1:
        if (texturesEnabled) {
            TextureEntry* texture = FindOverride(modifier, object);
            if (texture) {
                LoadOverrideTexture(texture, static_cast<GXTexMapID>((command->value >> 13) & 7), command->value);
                SetMaterialTexture(texture);
            } else if (modifier->texture) {
                CallList(&modifier->list);
                SetMaterialTexture(modifier->texture);
            } else {
                OSReport("*** WARNING ***:%s(%d):%s\n", "displayObject.cpp", 782, "Not exist texture for primitive. Use GEOSetTexture() etc.");
            }
            SetMaterialHook(modifier->hook);
        }
        break;
    case 2:
        CallList(&modifier->list);
        break;
    case 3:
        SetMaterialMode(command->value);
        SelectMaterial(&modifier->list);
        break;
    case 0x80:
        if (GetSpecularLightMask()) {
            ApplySpecularLighting(command->slot, command->amount);
            EnableMaterial(command->slot != 0);
            SelectMaterial(&modifier->list);
        }
        break;
    case 4:
        OSReport("*** WARNING ***:%s(%d):%s\n", "displayObject.cpp", 838, "'STATE_MTXLOAD' has no effects.");
        break;
    }
}

void ResetMaterial() {
    ClearBinding();
}

void SetMaterialMode(u32 mode) {
    material.mode = mode;
}

void EnableMaterial(bool enabled) {
    material.enabled = enabled;
}

void SetMaterialTexture(TextureEntry* entry) {
    TextureHeader* image = entry->image;
    material.width = image->width;
    material.height = image->height;
}

void SelectMaterial(DisplayList* list) {
    binding.dirty = true;
    if (list) {
        binding.list = list;
    }
}

void SetMaterialHook(MaterialHook* hook) {
    if (hook != binding.hook) {
        if (binding.hook) {
            binding.hook->End();
            binding.hook = 0;
        }
        if (hook) {
            binding.hook = hook;
            hook->Begin();
        }
        binding.dirty = true;
    }
}

void ApplyStages(TevSetup* setup, MaterialState* state) {
    if (stageCallback) {
        stageCallback(setup, state);
    } else {
        setup->Apply();
    }
}

void DrawInstance(const Mtx matrix) {
    Mtx modelView;
    PSMTXConcat(matrices[1], matrix, modelView);
    GXLoadPosMtxImm(modelView, GX_PNMTX0);
#ifdef AWL_HOST
    // A batch shares a display object across many independently culled plants.
    awl::gx::between::model(0, currentInstance->section, matrices[1], matrix);
#endif
    GXLoadNrmMtxImm(modelView, GX_PNMTX0);
#ifdef AWL_HOST
    awl::gx::between::normal();
#endif
    for (u32 i = 0; i < currentInstance->modifiers->count; ++i) {
        GplCommand* command = currentInstance->modifiers->items[i].command;
        if (command->data) {
            GXCallDisplayList(command->data, command->length);
        }
    }
}

void EndInstances() {
    FinishMaterial();
}

void* GplInstance::CopyVertices(GplResource* resource, void* buffer) {
    if (resource && resource->skin) {
        u32 bytes = resource->skinSize;
        bool own = false;
        if (!buffer) {
            own = true;
            buffer = DisplayAlloc(bytes, "DOCopyPositionArray");
        }
        vertices = buffer;
        memcpy(vertices, resource->skinBuffer, bytes);
        DCFlushRange(vertices, bytes);
        if (own) {
            flags |= OwnVertices;
            return 0;
        }
        return static_cast<u8*>(buffer) + bytes;
    }
    return 0;
}

void GplInstance::ReleaseVertices() {
    if (vertices) {
        if (flags & OwnVertices) {
            DisplayFree(vertices);
        }
        vertices = 0;
    }
}

void* GplInstance::PositionArray() {
    if (vertices) {
        return vertices;
    }
    return section->positions->data;
}

void* GplInstance::SkinArray() {
    return vertices;
}

void SetDisplayVertices(u8* data) {
    displayVertices = data;
}

u8* DisplayVertices() {
    return displayVertices;
}

void GplInstance::SetOverrides(TextureOverride* table, u32 count) {
    textures = table;
    textureCount = count;
    for (u32 i = 0; i < textureCount; ++i) {
        textures[i].slot = -1;
    }
}

TextureOverride* GplInstance::FindSlot(int slot) {
    for (u32 i = 0; i < textureCount; ++i) {
        TextureOverride* item = &textures[i];
        if (item->slot == slot) {
            return item;
        }
    }
    for (u32 i = 0; i < textureCount; ++i) {
        TextureOverride* item = &textures[i];
        if (item->slot == -1) {
            return item;
        }
    }
    return 0;
}

TextureEntry* FindOverride(GplModifier* modifier, GplInstance* object) {
    if (!object->textureCount) {
        return 0;
    }
    int slot = modifier->command->slot;
    for (u32 i = 0; i < object->textureCount; ++i) {
        TextureOverride* item = &object->textures[i];
        if (item->slot == -1) {
            return 0;
        }
        if (item->slot == slot) {
            return item->texture;
        }
    }
    return 0;
}
