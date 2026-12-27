#ifndef GAME_MODEL_PREVIEW_H
#define GAME_MODEL_PREVIEW_H

#include "game/ConsoleElement.h"
#include "game/ResidentSlots.h"

typedef ResidentSlot PreviewModel;
typedef SmallResidentSlot LargeAnimalModel;
typedef LargeResidentSlot SmallAnimalModel;
typedef ResidentResources PreviewInstance;

struct ModelPreview;

struct PreviewUpdate : UpdateTask {
    PreviewUpdate(ModelPreview* self) : owner(self) {}

    virtual ~PreviewUpdate();
    virtual s32 LateUpdate(u32);
    ModelPreview* owner;
};

template <int pass> struct PreviewDraw : DrawTask {
    PreviewDraw(ModelPreview* self) : owner(self) {}

    virtual s32 Draw(u32);
    ModelPreview* owner;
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
    GplResource* groundResource;
    GplInstance* ground;
    GplInstance* item;
    f32 depth, width, height, scale;
    f32 angle, radius;
    bool active, dataCD, visible;

    void SetRotation(f32 x, f32 y, f32 z);
    bool HasActor() const { return kind != 0 && kind != 6; }
    bool HasItem() const { return kind == 0; }

    template <class T> T* Part(T ResidentSlot::* member) {
        ResidentSlot* slot = NULL;
        switch (kind) {
        case 1: slot = actor; break;
        case 2:
        case 3: slot = animal; break;
        case 4: slot = pet; break;
        }
        return slot ? &(slot->*member) : NULL;
    }

    ResidentResources* GetRender() { return Part(&ResidentSlot::resources); }

    void Clear() {
        id = -1;
        kind = variant = 6;
    }
};

#endif
