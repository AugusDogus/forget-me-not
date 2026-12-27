#include "game/Field.h"
#include "game/MenuIcon.h"
#ifdef AWL_HOST
#include "game/IconGauge.h"
#include "game/ListMenu.h"
#include "game/MenuCounters.h"
#include "game/Spinner.h"
#endif

extern "C" const u32 consoleFadeFlag;

#ifdef AWL_HOST
#include "game/IconElement.h"
typedef IconElement MenuArrow;
#else
struct MenuArrow {
    u8 prefix[0x9C];
    f32 startAlpha, finalAlpha;
    s32 fadeFrames;
    bool fading, fadeMode;
    u8 fieldAA[0x128 - 0xAA];
    u32 flags;
    f32 rate, alpha, alphaStep;
    s16 fadeCounter, scaleCounter;
    u8 frame;
    bool active;
    u8 field13E[0x168 - 0x13E];
    s32 frames, speed;
    bool fadeOut, visible, steady;

    void Fade(s32 duration, f32 start, f32 end) {
        flags |= consoleFadeFlag;
        alpha = start;
        alphaStep = (end - start) / duration;
        fadeCounter = duration;
        active = false;
        fading = true;
        fadeFrames = duration;
        startAlpha = start;
        finalAlpha = end;
        fadeMode = false;
    }

    void StartFade() {
        if (!steady) {
            if (fadeOut) {
                Fade(frames, 0.0f, -255.0f);
                return;
            }
            Fade(frames, -255.0f, 0.0f);
        }
    }
};

#endif

struct ClockLabel;
struct IconElement;
struct IconGauge;
struct ListMenu;
struct MenuTab;
struct MoneyCounter;
struct NumberCounter;
struct NumberPicker;
struct Spinner;

extern "C" {
void PlayPlayerActionMotionAtSpeed(PreviewModel*, s32, s32, s32, s32, s32, f32);
void SetActorDisplayExpression(PreviewModel*, s32);
void SetCatModelTextureFrame(SmallAnimalModel*, s32);
void DrawIconElement(IconElement*);
s32 DrawModelPreview(MenuIconModel*, u32);
s32 DrawPreviewGround(MenuIconModel*);
s32 DrawMenuIconLayers(MenuIcon*);
s32 DrawMenuIconModel(MenuIcon*, u32);
void DrawNumberPickerIcons(NumberPicker*);
void MeasureListMenuColumns(ListMenu*);
void LayoutListMenu(ListMenu*);
void DrawListMenuLabels(ListMenu*);
void DrawConsoleItemIcon(ConsoleItem*);
void OpenAgcWindowImmediately(LabelFrame*);
void CloseAgcWindowImmediately(LabelFrame*);
void DrawAgcWindowIfVisible(LabelFrame*);

const u8* FormatClippedLabelText(ClippedLabel& self) {
    FormatMenuItemName(&self.text, self.item);
    const u8* message = GetTextBufferData(&self.text);
    self.label.SetText(message);
    return GetTextBufferData(&self.text);
}

const u8* FormatNamedLabelText(NamedLabel& self) {
    FormatClippedLabelText(self);
    CopyTextBuffer(&self.name, &self.text);
    return GetTextBufferData(&self.text);
}

#ifdef AWL_HOST
ConsoleItem* ConfigureConsoleItemFade(ConsoleItem*, bool, s32, f32, f32, bool);

void StartMenuArrowFade(MenuArrow* self) {
    if (!self->steady) {
        ConfigureConsoleItemFade(&self->item, true, self->frames,
                                 self->fadeOut ? 0.0f : -255.0f,
                                 self->fadeOut ? -255.0f : 0.0f, false);
    }
}
#else
void StartMenuArrowFade(MenuArrow* self) {
    self->StartFade();
}
#endif
}

#ifndef AWL_HOST
struct ListMenu {
    u8 prefix[8];
    LabelFrame box;
    u8 field40[0x2A4 - 0x40];
    Point position, offset;
    f32 depth;
    s32 width, height;
    s32 firstWidth, totalWidth;
    MenuTextBuffer* values;
    MenuTextBuffer* details;
    s32 count, selected;
    bool active, hasValues, hasDetails, showMarker, showFrame;
};
#endif

extern "C" {
s32 DrawQueuedIconElement(MenuDrawTask<IconElement>* task) {
    DrawIconElement(task->owner);
    return 0;
}

MoneyCounter* SetMoneyCounterValue(MoneyCounter* self, s32 target) {
#ifdef AWL_HOST
    self->target = target;
    self->step = (target - self->value) / 45;
    self->frames = 45;
#else
    Field<s32>(self, 0x104) = target;
    Field<s32>(self, 0x108) = (Field<s32>(self, 0x104) - Field<s32>(self, 0x100)) / 45;
    Field<s32>(self, 0x10C) = 45;
#endif
    return self;
}

NumberCounter* SetNumberCounterValue(NumberCounter* self, s32 target) {
#ifdef AWL_HOST
    self->target = target;
    self->step = (target - self->value) / 45;
    self->frames = 45;
#else
    Field<s32>(self, 0x68) = target;
    Field<s32>(self, 0x6C) = (Field<s32>(self, 0x68) - Field<s32>(self, 0x64)) / 45;
    Field<s32>(self, 0x70) = 45;
#endif
    return self;
}

void DrawNumberCounterIcon(NumberCounter* self) {
#ifdef AWL_HOST
    ConsoleItem* icon = self->icon;
#else
    ConsoleItem* icon = Field<ConsoleItem*>(self, 0x54);
#endif
    if (icon) {
        DrawConsoleItemIcon(icon);
    }
}

void SetClockLabelPosition(ClockLabel* self, Point* position) {
    Field<Point>(self, 0x1D0).x = position->x;
    Field<Point>(self, 0x1D0).y = position->y;
}

void SetModelPreviewPosition(MenuIconModel* self, Point* position) {
    self->position.x = position->x;
    self->position.y = position->y;
}

void SetPreviewCharacterExpression(MenuIconModel* self, s32 expression) {
    SetActorDisplayExpression(self->actor, expression);
}

void SetPreviewPetTextureFrame(MenuIconModel* self, s32 frame) {
    SetCatModelTextureFrame(self->pet, frame);
}

void PlayPreviewCharacterMotion(MenuIconModel* self, s32 action, f32 speed) {
    if (self->kind == 1) {
        PlayPlayerActionMotionAtSpeed(self->actor, action, 0x35, 0, 0, 4, speed);
    }
}

#ifdef AWL_HOST
s32 DrawQueuedModelPreview(PreviewDraw<0>* task, u32 events) {
#else
s32 DrawQueuedModelPreview(MenuDrawTask<MenuIconModel>* task, u32 events) {
#endif
    return DrawModelPreview(task->owner, events);
}

#ifdef AWL_HOST
s32 DrawQueuedPreviewGround(PreviewDraw<2>* task, u32) {
#else
s32 DrawQueuedPreviewGround(MenuDrawTask<MenuIconModel>* task) {
#endif
    return DrawPreviewGround(task->owner);
}

MenuIcon* StartMenuIconScale(MenuIcon* self, f32 target) {
    self->ScaleTo(target);
    return self;
}

void ReleaseMenuIconCountText(MenuIcon* self) {
    ClearTextBuffer(&self->prefix);
    ClearTextBuffer(&self->countText);
}

MenuIcon* UpdateMenuIconScale(MenuIcon* self) {
    if (self->timer > 0) {
        self->scale += self->step;
        --self->timer;
    } else {
        self->scale = self->target;
    }
    return self;
}

MenuIcon* SetMenuIconOverlayVisible(MenuIcon* self, bool visible) {
    self->showOverlay = visible;
    self->ResetSpin();
    return self;
}

MenuIcon* SetMenuIconSpinning(MenuIcon* self, bool spinning) {
    self->spinning = spinning;
    self->ResetSpin();
    return self;
}

s32 DrawQueuedMenuIconLayers(MenuDrawTask<MenuIcon>* task) {
    return DrawMenuIconLayers(task->owner);
}

s32 DrawQueuedMenuIconModel(MenuDrawTask<MenuIcon>* task, u32 events) {
    return DrawMenuIconModel(task->owner, events);
}

void SetMenuTabDepth(MenuTab* self, f32 depth) {
    Field<f32>(self, 0x10) = depth;
    Field<f32>(self, 0x28) = Field<f32>(self, 0x10);
}

s32 DrawNumberPickerMarkerPass(MenuDrawTask<NumberPicker>* task) {
    DrawNumberPickerIcons(task->owner);
    return 0;
}

Spinner* SetSpinnerSelection(Spinner* self, s32 selection) {
#ifdef AWL_HOST
    if (selection >= 0 && selection <= self->count) self->selected = selection;
#else
    if (selection >= 0 && selection <= Field<s32>(self, 0x1C)) {
        Field<s32>(self, 0x20) = selection;
    }
#endif
    return self;
}

void SetListMenuEntries(ListMenu* self, MenuTextBuffer* values, MenuTextBuffer* details, s32 count) {
    self->values = values;
    self->details = details;
    self->count = count;
    if (self->values != NULL) {
        self->hasValues = true;
    } else {
        self->hasValues = false;
    }
    if (self->details != NULL) {
        self->hasDetails = true;
    } else {
        self->hasDetails = false;
    }
    LayoutListMenu(self);
    if (self->hasDetails) {
        MeasureListMenuColumns(self);
    }
}

#ifdef AWL_HOST
void SetListMenuPosition(ListMenu* self, const Point* position) {
#else
void SetListMenuPosition(ListMenu* self, Point* position) {
#endif
    self->position.x = position->x;
    self->position.y = position->y;
    LayoutListMenu(self);
}

void SetListMenuOffset(ListMenu* self, f32 x, f32 y) {
    self->offset.x = x;
    self->offset.y = y;
    LayoutListMenu(self);
}

ListMenu* SetListMenuSelection(ListMenu* self, s32 selection) {
    if (selection >= 0 && selection <= self->count) {
        self->selected = selection;
    }
    return self;
}

void OpenListMenu(ListMenu* self) {
    if (self->box.state != LabelFrame::Open) {
        OpenAgcWindowImmediately(&self->box);
        self->selected = 0;
    }
    self->active = true;
}

void CloseListMenu(ListMenu* self) {
    if (self->box.state == LabelFrame::Open) {
        CloseAgcWindowImmediately(&self->box);
    }
    self->active = false;
}

s32 DrawListMenuFrame(MenuDrawTask<ListMenu>* task) {
    ListMenu* menu = task->owner;
    if (menu->active && menu->hasValues && menu->showFrame && menu->count > 0) {
        DrawAgcWindowIfVisible(&menu->box);
    }
    return 0;
}

#ifdef AWL_HOST
s32 DrawListMenuTextPass(MenuDrawTask<ListMenu, 2>* task) {
#else
s32 DrawListMenuTextPass(MenuDrawTask<ListMenu>* task) {
#endif
    DrawListMenuLabels(task->owner);
    return 0;
}

IconGauge* SetIconGaugeCount(IconGauge* self, s32 count) {
    if (count < 0) {
        count = 0;
    }
    if (count >= 20) {
        count = 19;
    }
#ifdef AWL_HOST
    self->count = count;
#else
    Field<s32>(self, 0x1AE0) = count;
#endif
    return self;
}
}

#ifdef AWL_HOST
void ListMenu::SetPosition(const Point* point) { SetListMenuPosition(this, point); }

template <> s32 MenuDrawTask<ListMenu, 0>::Draw(u32) {
    return DrawListMenuFrame(this);
}

template <> s32 MenuDrawTask<ListMenu, 2>::Draw(u32) {
    return DrawListMenuTextPass(this);
}
#endif
