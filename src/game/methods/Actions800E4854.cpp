#include "game/ConsoleItem.h"
#include "game/MenuRenderer.h"

#ifdef AWL_HOST
#include "game/AgcSprite.h"
#else
struct AgcSprite {
    enum { Animated = 1 };

    virtual ~AgcSprite();
    u8 frame;
    TexturePalette* textures;
    Agc* resource;
    AgcGroup group;
    AgcAnimation animation;
};
#endif

#ifdef AWL_HOST
#include "game/IconElement.h"
typedef IconElement MenuArrow;
#else
struct MenuArrow : ConsoleElement {
    enum { FadeFlag = 2 };

    ConsoleItem item;
    Point position;
    f32 depth;
    s32 frames, speed;
    u8 fadeOut;
    bool visible, steady;
    MenuDrawTask<MenuArrow> task;
};
#endif

extern "C" {
void UpdateConsoleItemAnimation(ConsoleItem*);
void StartMenuArrowFade(MenuArrow*);
void DrawConsoleItemIcon(ConsoleItem*);
void SetAgcNodeAlphaOffset(AgcNode*, s16);
void UpdateAgcAnimation(AgcAnimation*);
TextureEntry* GetAgcQuadTextureEntry(TexturePalette*, Agc*, u32, u32, u32, u32);

TextureEntry* GetAgcSpriteQuadTexture(AgcSprite* sprite, u32 frame, u32 quad) {
#ifdef AWL_HOST
    return GetAgcQuadTextureEntry(sprite->texture, sprite->resource, sprite->animation.rootIndex,
#else
    return GetAgcQuadTextureEntry(sprite->textures, sprite->resource, sprite->animation.rootIndex,
#endif
                                  sprite->animation.groupIndex, frame, quad);
}

void UpdateAgcSpriteAnimation(AgcSprite* sprite) {
    if (sprite->frame == AgcSprite::Animated) {
        UpdateAgcAnimation(&sprite->animation);
    }
}

void DrawIconElement(MenuArrow* arrow) {
    if (arrow->visible) {
        DrawConsoleItemIcon(&arrow->item);
    }
}

void UpdateMenuArrowAnimation(MenuArrow* arrow) {
    --arrow->frames;
    if (arrow->frames <= 0) {
        arrow->fadeOut = ~arrow->fadeOut & 1;
        arrow->frames = 30 / arrow->speed;
        StartMenuArrowFade(arrow);
    } else {
        UpdateConsoleItemAnimation(&arrow->item);
    }
    if (arrow->steady) {
        ConsoleItem& item = arrow->item;
        if (item.flags & MenuArrow::FadeFlag) {
            item.flags &= ~MenuArrow::FadeFlag;
            if (item.restore) {
                item.alpha = 0.0f;
            }
            item.alphaStep = 0.0f;
            item.fadeCounter = 0;
            item.active = false;
        }
        item.alpha = 0.0f;
        if (item.frame) {
            SetAgcNodeAlphaOffset(&item.animation, (s16)item.alpha);
            return;
        }
        SetAgcNodeAlphaOffset(&item.group, (s16)item.alpha);
    }
}
}

#ifdef AWL_HOST
#include "game/MenuCounters.h"
#else
struct CounterLabel : ConsoleElement {
    MenuTextBuffer text;
    MenuRenderer renderer;
    Point position;
    f32 depth;
};

struct LabelPart {
    MenuTextBuffer text;
    MenuRenderer renderer;
    s32 width, height;
};

struct SplitLabel : ConsoleElement {
    LabelPart first, second;
    Point position;
    f32 depth;
};
#endif

extern "C" {
s32 DrawOutlinedText(MenuRenderer*, const u8*, u32, u32, u32);

void ApplyMenuCaptionName(NamedLabel* caption) {
    CopyTextBuffer(&caption->text, &caption->name);
    const u8* name = GetTextBufferData(&caption->text);
    caption->label.SetText(name);
}

void SetMenuSeasonLabelDepth(CounterLabel* label, f32 depth) {
    label->depth = depth;
    label->renderer.SetDepth(label->depth);
}

s32 DrawMenuSeasonLabel(MenuDrawTask<CounterLabel>* task, u32) {
    CounterLabel* label = task->owner;
    DrawOutlinedText(&label->renderer, GetTextBufferData(&label->text), 0, 0, 0);
    return 0;
}

void SetMenuDayLabelDepth(SplitLabel* label, f32 depth) {
    label->depth = depth;
    label->first.renderer.SetDepth(label->depth);
    label->second.renderer.SetDepth(label->depth);
}

s32 DrawMenuDayLabel(MenuDrawTask<SplitLabel>* task, u32) {
    SplitLabel* label = task->owner;
    DrawOutlinedText(&label->first.renderer, GetTextBufferData(&label->first.text), 0, 0, 0);
    DrawOutlinedText(&label->second.renderer, GetTextBufferData(&label->second.text), 0, 0, 0);
    return 0;
}
}
