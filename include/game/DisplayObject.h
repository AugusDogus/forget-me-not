#ifndef GAME_DISPLAY_OBJECT_H
#define GAME_DISPLAY_OBJECT_H

#include "game/GplModifier.h"

struct TevSetup;
struct TextureOverride {
    int slot;
    TextureEntry* texture;
};

struct GplInstance {
    enum { OwnVertices = 1, OwnInstance = 2 };

    GplSection* section;
    Mtx transform;
    void* vertices;
    u32 flags;
    bool visible, overrideColor;
    GXColor color;
    SectionModifiers* modifiers;
    TextureOverride* textures;
    u32 textureCount;

    void SetVertices(void* data);
    void Initialize(GplResource* resource, u16 index);
    void Initialize();
    MtxPtr Matrix();
    void Hide();
    void Show();
    void SetMatrix(const Mtx matrix);
    void SetTexture(u32 slot, TextureEntry* texture);
    void SetColor(const GXColor& value);
    void ClearColor();
    void Draw(MtxPtr view, int flags, ...);
    void* CopyVertices(GplResource* resource, void* buffer);
    void ReleaseVertices();
    void* PositionArray();
    void* SkinArray();
    void SetOverrides(TextureOverride* table, u32 count);
    TextureOverride* FindSlot(int slot);
};

void* PlaceDisplayObject(GplInstance** out, GplResource* resource, u16 index, void* storage);
void* PlaceDisplayObjectWithTextures(GplInstance** out, GplResource* resource, u16 index,
                                     u32 textureCount, void* storage);
void CreateDisplayObject(GplInstance** out, GplResource* resource, u16 index, const char* name);
void ReleaseDisplayObject(GplInstance** out);
u32 DisplayObjectSize();
u32 DisplayObjectSize(u32 textures);
bool IsEmpty(GplInstance* object);

typedef void (*MaterialCallback)(MaterialState*);
typedef void (*StageCallback)(TevSetup*, MaterialState*);
void EnableTextures(bool enabled);
void SetMaterialCallback(MaterialCallback callback);
void SetStageCallback(StageCallback callback);
void SetDisplayMatrix(u32 index, const Mtx matrix);
MtxPtr GetDisplayMatrix(u32 index);
void InitializeDisplay();
void RenderObject(GplInstance* object);
void ApplyModifier(GplModifier* modifier, GplInstance* object);
void SelectMaterial(DisplayList* list);
void SetMaterialHook(MaterialHook* hook);
void ApplyStages(TevSetup* setup, MaterialState* state);
void BeginInstances(GplInstance* object);
void DrawInstance(const Mtx matrix);
void EndInstances();
void SetDisplayVertices(u8* data);
u8* DisplayVertices();
TextureEntry* FindOverride(GplModifier* modifier, GplInstance* object);

#endif
