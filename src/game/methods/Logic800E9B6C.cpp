#include "game/DisplayObject.h"
#include "game/Directions.h"
#include "game/Item.h"
#include "game/Screen.h"

extern "C" void* __memcpy(void*, const void*, u32);

struct ItemBounds {
    Vec minimum;
    Vec maximum;
    f32 radius;
};

#ifdef AWL_HOST
#include "game/ModelPreview.h"
#endif

namespace PreviewItem {
#ifdef AWL_HOST
typedef ModelPreview View;
#else
struct Character;

struct View {
    enum Kind { Item = 0, Empty = 6 };

    u8 data[8];
    f32 x;
    f32 y;
    Vec rotation;
    u8 data1C[0x70];
    s32 id;
    s32 kind;
    s32 mode;
    s32 field98;
    Character* character;
    Character* animal;
    Character* guest;
    s32 fieldA8;
    GplInstance* overlay;
    GplInstance* item;
    f32 depth;
    f32 width;
    f32 height;
    f32 scale;
    f32 angle;
    f32 radius;
    bool drawOverlay;
    bool flagCD;
    bool usePreset;

    bool HasItem() const {
        bool visible = false;
        if (kind == Item && kind != Empty) {
            visible = true;
        }
        return visible;
    }
};

#endif

typedef f32 Projection[4][4];

extern "C" {
double tan(double);
void C_MTXFrustum(Projection, f32, f32, f32, f32, f32, f32);
void GXGetViewportv(f32*);
extern const Vec lbl_80251554;
extern GXColor lbl_803477C0;
extern GXColor lbl_803477C4;
ItemBounds GetItemSymbolBounds(const ItemInfo** item);
extern u8 menuLight[];
void SetLightSpotParameters(void*, s32, f32);
void SetLightDistanceAttenuation(void*, s32, f32, f32);
void SetLightColor(void*, const GXColor*);
void TransformLightToView(void*, Mtx);
void ClearDisplayLights();
void AddDiffuseLight(void*);
#ifdef AWL_HOST
void SetAmbientLighting(GXColor);
#else
void SetAmbientLighting(const GXColor*);
#endif
}

static inline void SetViewport(View* self, Projection projection, f32* saved, f32* viewport) {
    GXGetProjectionv(saved);
    GXGetViewportv(viewport);
    GXSetProjection(projection, GX_PERSPECTIVE);
    f32 depth = 0.0009765625f * self->depth;
#ifdef AWL_HOST
    gScreen->UpdateViewport(0.0f, depth > 1.0f ? 1.0f : depth);
#else
    GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], 0.0f,
                  depth > 1.0f ? 1.0f : depth);
#endif
}

static inline void Restore(f32* saved, f32* viewport) {
    GXSetProjectionv(saved);
    GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], viewport[4], viewport[5]);
}

extern "C" s32 DrawItemModelPreview(View* self, u32) {
    if (self->HasItem()) {
        Projection projection;
        Mtx transform;
        Mtx rotation;
        Mtx camera;
        f32 saved[7];
        ItemBounds bounds;
        f32 viewport[6];

        Vec eye = origin;
        Vec up = lbl_80251554;
        Vec position = origin;
        Vec center = origin;
        Vec target = center;
        s32 id = self->id;
        const ItemInfo* item = itemTable;
        item += id;
        const ItemBounds& source = GetItemSymbolBounds(&item);
        __memcpy(&bounds, &source, sizeof(bounds));

        f32 focalY;
        f32 zoom = self->radius;
        f32 cot = 1.0f / f32(tan(0.017453292f * self->angle));
        position.x = 0.0f;
        position.y = -(bounds.maximum.y - bounds.minimum.y) / 2.0f;
        position.z = 0.0f;
        PSMTXIdentity(transform);
        PSMTXTransApply(transform, transform, position.x, position.y, position.z);
        f32 scale = 0.8f * self->width;
        PSMTXScaleApply(transform, transform, scale, scale, scale);
        self->item->SetMatrix(transform);

        eye.z = 2.0f * bounds.radius * (focalY = 240.0f * cot) / zoom;
        PSMTXIdentity(transform);
        PSMTXIdentity(rotation);
        PSMTXRotRad(rotation, 'z', self->rotation.z);
        PSMTXConcat(transform, rotation, transform);
        PSMTXRotRad(rotation, 'y', self->rotation.y);
        PSMTXConcat(transform, rotation, transform);
        PSMTXRotRad(rotation, 'x', self->rotation.x);
        PSMTXConcat(transform, rotation, transform);
        PSMTXMultVec(transform, &eye, &eye);
        C_MTXLookAt(camera, &eye, &up, &target);

        TransformLightToView(menuLight, camera);
        SetLightSpotParameters(menuLight, 0, 0.0f);
        SetLightDistanceAttenuation(menuLight, 0, 0.0f, 0.0f);
        GXColor color = lbl_803477C0;
        SetLightColor(menuLight, &color);
        ClearDisplayLights();
        AddDiffuseLight(menuLight);
        GXColor ambient = lbl_803477C4;
#ifdef AWL_HOST
        SetAmbientLighting(ambient);
#else
        SetAmbientLighting(&ambient);
#endif

        f32 focalX = 320.0f * cot;
        s32 width = gScreen->mode->fbWidth;
        s32 height = gScreen->mode->efbHeight;
        width = 640 - width;
        f32 x = 0.5f * width;
        f32 y = 0.5f * (480 - height);
#ifdef AWL_HOST
        f32 px = self->position.x;
        f32 py = self->position.y;
#else
        f32 px = self->x;
        f32 py = self->y;
#endif
        C_MTXFrustum(projection, -(-240.0f + y - py) / focalY, -(240.0f - y - py) / focalY,
                     (-320.0f + x - px) / focalX, (320.0f - x - px) / focalX, 1.0f, 1024.0f);
        SetViewport(self, projection, saved, viewport);
        self->item->Draw(camera, 0);
        Restore(saved, viewport);
    }
    return 0;
}

} // namespace PreviewItem
