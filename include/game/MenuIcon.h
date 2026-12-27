#ifndef GAME_MENU_ICON_H
#define GAME_MENU_ICON_H

#include "game/ConsoleIcon.h"
#include "game/MenuRenderer.h"

struct GplInstance;
struct GplResource;
#ifdef AWL_HOST
#include "game/ModelPreview.h"
typedef ModelPreview MenuIconModel;
#else
struct PreviewModel;
struct LargeAnimalModel;
struct SmallAnimalModel;

struct MenuIconModel : ConsoleElement {
    MenuIconModel(f32);
    virtual ~MenuIconModel();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    Point position;
    Vec rotation;
    UpdateTask update;
    u8 data34[0x3C];
    DrawTask draw;
    u32 field88;
    s32 id, kind, variant, field98;
    PreviewModel* actor;
    LargeAnimalModel* animal;
    SmallAnimalModel* pet;
    GplResource* groundResource;
    GplInstance* ground;
    GplInstance* item;
    f32 depth, width, height, scale;
    f32 angle, radius;
    bool active, fieldCD, visible;

    void SetRotation(f32 x, f32 y, f32 z);
};

#endif

struct MenuIcon : ConsoleElement {
    MenuIcon();
    virtual ~MenuIcon();
    virtual void SetState(s32);
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual DrawTask* TextPass();
    virtual DrawTask* FourthPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    ConsoleIcon background, overlay;
    MenuTextBuffer prefix, countText;
    MenuRenderer renderer;
    Point position;
    Vec rotation;
    f32 depth;
    MenuIconModel* model;
    Agc* resource;
    AgcGroup* group;
    AgcAnimation* animation;
    f32 scale, target, step;
    s32 timer;
    Vec spin;
    s32 item, actor, count;
    u8 enlarged, spinning, selected, showOverlay, hasIcon, animated, showBackground;
    MenuDrawTask<MenuIcon, 0> back;
    MenuDrawTask<MenuIcon, 1> label;
    MenuDrawTask<MenuIcon, 2> front;

    void ClearIcon();
    void ClearModel();
    void SetSize(s32 mode);

    void ResetSpin() {
        spin = rotation;
    }

    void ScaleTo(f32 value) {
        target = value;
        step = (target - scale) / 10.0f;
        timer = 10;
    }
};

extern "C" {
void SetMenuIconItem(MenuIcon*, s32);
void SetMenuIconQuantity(MenuIcon*, s32);
void SetMenuIconSelected(MenuIcon*, u8);
void SetMenuIconRotation(MenuIcon*, f32, f32, f32);
void SetActorModelPreview(MenuIconModel*, s32);
void LoadModelPreviewGround(MenuIconModel*);
}

#endif
