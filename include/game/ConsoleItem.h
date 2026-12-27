#ifndef GAME_CONSOLE_ITEM_H
#define GAME_CONSOLE_ITEM_H

#include "game/ConsoleIcon.h"

struct ConsoleItem;

struct ItemDrawTask : DrawTask {
    explicit ItemDrawTask(ConsoleItem* item) : owner(item) {}
    virtual ~ItemDrawTask();

    ConsoleItem* owner;
    virtual s32 Draw(u32);
};

struct ConsoleItem : ConsoleElement {
    ConsoleItem();
    explicit ConsoleItem(Agc* data, u16 root = 0, u16 group = 0, u8 frame = 0,
                         AgcFrame* source = NULL);
    virtual ~ConsoleItem();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual void SetTarget(const Point*);
    virtual void GetTarget(Point*);

    AgcGroup group;
    AgcAnimation animation;
    f32 startAlpha, finalAlpha;
    s32 fadeFrames;
    bool fading, fadeMode;
    f32 startScale, finalScale;
    s32 scaleFrames;
    bool scaling, scaleMode;
    Vec rotation, angularStep;
    Vec scale, savedScale, scaleStep;
    Point position, target, remaining;
    Agc* icon;
    Overlay* first;
    Overlay* second;
    f32 depth;
    s32 firstKind, secondKind;
    u32 flags;
    f32 rate, alpha, alphaStep;
    s16 fadeCounter, scaleCounter;
    u8 frame;
    bool active, restore, repeat;
    ItemDrawTask draw;

    void Fade(s32 frames, f32 start, f32 end);

    void Select(Agc* data, u8 root, u8 index, u8 animate) {
        icon = data;
        group.resource = data;
        animation.resource = data;
        group.Select(root, index);
        animation.Select(root);
        frame = animate;
    }

    void RefreshPosition() {
        if (icon) {
            f32 y = position.y;
            group.position.x = position.x;
            group.position.y = y;
            y = position.y;
            animation.position.x = position.x;
            animation.position.y = y;
        }
        if (first) {
            first->SetPosition(&position);
        }
        if (second) {
            second->SetPosition(&position);
        }
    }
};

#endif
