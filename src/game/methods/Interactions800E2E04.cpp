#include "game/AgcSprite.h"
#include "game/ConsoleItem.h"
#include "game/MenuIcon.h"

extern "C" {
void SetAgcNodeAlphaOffset(AgcNode*, s16);
void SelectAgcAnimationRoot(AgcAnimation*, u32);
void SelectAgcGroup(AgcGroup*, u32, u32);
extern const u32 consoleFadeFlag;

void UpdateConsoleItemFade(ConsoleItem* self) {
    --self->fadeCounter;
    if (self->fadeCounter >= 0) {
        self->alpha += self->alphaStep;
        if (self->frame) {
            SetAgcNodeAlphaOffset(&self->animation, self->alpha);
            return;
        }
        SetAgcNodeAlphaOffset(&self->group, self->alpha);
        return;
    }
    if (self->restore) {
        self->alpha = 0.0f;
    }
    if (self->repeat) {
        f32 delta, start, end;
        bool enabled;
        s32 frames;
        bool mode;
        enabled = self->fading;
        mode = self->fadeMode;
        end = self->finalAlpha;
        start = self->startAlpha;
        frames = self->fadeFrames;
        if (enabled) {
            delta = end - start;
            self->flags |= consoleFadeFlag;
            self->alpha = start;
            if (delta != 0.0f) {
                self->alphaStep = delta / frames;
            } else {
                self->alphaStep = 0.0f;
            }
            self->fadeCounter = frames;
            self->active = mode;
            self->fading = enabled;
            self->fadeFrames = frames;
            self->startAlpha = start;
            self->finalAlpha = end;
            self->fadeMode = mode;
            return;
        }
        self->flags &= ~2U;
        if (self->restore) {
            self->alpha = 0.0f;
        }
        self->alphaStep = 0.0f;
        self->fadeCounter = 0;
        self->active = false;
        return;
    }
    self->flags &= ~2U;
    self->alphaStep = 0.0f;
    self->fadeCounter = 0;
    self->active = false;
}

void ConfigureAgcSprite(AgcSprite* self, Agc* data, AgcSprite::Textures* texture, u32 root, u32 group, u8 frame) {
    self->texture = texture;
    self->resource = data;
    self->group.resource = data;
    self->animation.resource = data;
    s32 rootIndex = root;
    SelectAgcAnimationRoot(&self->animation, rootIndex);
    SelectAgcGroup(&self->group, rootIndex, group);
    self->frame = frame;
}
}

struct ShadowManager;

extern "C" {
void PSMTXMultVecArray(const Mtx, const Vec*, Vec*, u32);
void ReleasePreviewGround(MenuIconModel*);
void SetShadowWorldBounds(ShadowManager*, Vec*, s32);
void CreateGplInstance(GplInstance**, GplResource*, u16, const char*);
void LoadTexturedGplResource(GplResource**, const char*);
void BuildAxisRotationMatrix(Mtx, char, f32);
extern const Vec lbl_80251518[];
extern Vec lbl_802F3844[];
extern ShadowManager* gShadowManager;

void LoadModelPreviewGround(MenuIconModel* self) {
    Mtx transform;
    ReleasePreviewGround(self);
    self->active = true;
    LoadTexturedGplResource(&self->groundResource, "2dground.gpl");
    CreateGplInstance(&self->ground, self->groundResource, 0, NULL);
    BuildAxisRotationMatrix(transform, 'x', 0.34906584f);
    PSMTXTransApply(transform, transform, 0.0f, 0.0f, 0.0f);
    PSMTXMultVecArray(transform, lbl_80251518, lbl_802F3844, 4);
    SetShadowWorldBounds(gShadowManager, lbl_802F3844, 4);
}
}
