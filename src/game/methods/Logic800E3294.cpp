#include "game/ConsoleItem.h"
#include "game/MenuRenderer.h"
#ifdef AWL_HOST
#include "game/MenuCounters.h"
#include <new>
#endif

extern "C" {
extern Point lbl_8034CDC8, lbl_8034CDD0;
void SetMenuLabelColors(MenuTextLabel*, u32, u32);
}

MenuTextLabel::MenuTextLabel(s32 font)
    : position(defaultMenuLabelPosition), offset(defaultMenuLabelOffset), depth(500.0f),
      renderer(font, labelWhite, labelTransparent), task(this) {
    SetMenuLabelColors(this, labelWhite, labelBlack);
    GetMenuFontSize(font, width, height);
}

MenuTextLabel::~MenuTextLabel() {}

extern "C" void SetMenuLabelColors(MenuTextLabel* self, u32 foreground, u32 background) {
    self->SetColors(foreground, background);
}

#ifndef AWL_HOST
struct CounterLabel : ConsoleElement {
    CounterLabel(s32 font);
    virtual ~CounterLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass();
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    MenuTextBuffer text;
    MenuRenderer renderer;
    Point position;
    f32 depth;
    s32 width, height;
    s32 count;
    MenuDrawTask<CounterLabel> task;
};
#endif

extern "C" void SetMenuSeasonLabelColors(CounterLabel*, u32, u32);
extern "C" void SetMenuSeasonLabel(CounterLabel*, s32);

CounterLabel::CounterLabel(s32 font)
    : renderer(font, labelWhite, labelTransparent), position(lbl_8034CDC8), depth(500.0f), count(0),
      task(this) {
    SetMenuSeasonLabelColors(this, labelBlack, labelWhite);
    GetMenuFontSize(font, width, height);
    SetMenuSeasonLabel(this, count);
}

CounterLabel::~CounterLabel() {}

#ifndef AWL_HOST
struct LabelPart {
    LabelPart(s32 font) : renderer(font, labelWhite, labelTransparent) {}

    MenuTextBuffer text;
    MenuRenderer renderer;
    s32 width, height;
};
#endif

#ifndef AWL_HOST
struct SplitLabel : ConsoleElement {
    SplitLabel(s32 firstFont, s32 secondFont);
    virtual ~SplitLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass();
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    LabelPart first, second;
    Point position;
    f32 depth;
    u16 count;
    MenuDrawTask<SplitLabel> task;
};
#endif

extern "C" void SetMenuDayNumberColors(SplitLabel*, u32, u32);
extern "C" void SetMenuDaySuffixColors(SplitLabel*, u32, u32);
extern "C" void SetMenuDayLabel(SplitLabel*, u16);

SplitLabel::SplitLabel(s32 firstFont, s32 secondFont)
    : first(firstFont), second(secondFont), position(lbl_8034CDD0), depth(500.0f), count(0),
      task(this) {
    SetMenuDayNumberColors(this, labelWhite, labelBlack);
    SetMenuDaySuffixColors(this, labelBlack, labelWhite);
    switch (firstFont) {
    case 3:
        first.width = 16;
        first.height = 32;
        break;
    case 2:
        first.width = 12;
        first.height = 24;
        break;
    }
    switch (secondFont) {
    case 0:
        second.width = 24;
        second.height = 24;
        break;
    case 1:
        second.width = 16;
        second.height = 16;
        break;
    }
    SetMenuDayLabel(this, count);
}

SplitLabel::~SplitLabel() {}

void SplitLabel::SetPosition(const Point* point) {
    position.x = point->x;
    position.y = point->y;
    first.renderer.SetPosition(position.x, position.y);
    second.renderer.SetPosition(position.x + first.width * 3,
                                position.y + (first.height - second.height));
}

#ifndef AWL_HOST
struct PairLabel : ConsoleElement {
    PairLabel(s32 font);
    virtual ~PairLabel();
    virtual bool Register(TaskManager*);
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    MenuTextLabel first, second;
    u8 data138[0x14];
    s32 mode, index, timer;
};
#endif

#ifdef AWL_HOST
PairLabel::PairLabel(s32 font) : first(font), second(font), digits(2), firstNumber(0), secondNumber(0) {}

void CounterLabel::SetPosition(const Point* point) {
    position = *point;
    renderer.SetPosition(point->x, point->y);
}
#else
PairLabel::PairLabel(s32 font) : first(font), second(font), mode(2), index(0), timer(0) {}
#endif

PairLabel::~PairLabel() {}

extern "C" {
extern Point lbl_8034AD3C;
extern Agc* activeMenu;
void SetWindowAnimationDuration(LabelFrame::Timer*, u32);
void UpdateAgcWindowTransition(LabelFrame*);
void OpenAgcWindowImmediately(LabelFrame*);
void CalculateClippedLabelPosition(ClippedLabel*, Point*);
s32 GetClippedLabelWidth(ClippedLabel*);
s32 GetClippedLabelHeight(ClippedLabel*);
f32 GetClippedLabelDepth(ClippedLabel*);
s32 CountMessageGlyphs(const u8*);
}

ClippedLabel::ClippedLabel()
    : ConsoleItem(NULL, 0, 0, 0, NULL), label(1),
      box(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1, 0, LabelFrame::Closed, 0x100, 0x33), offset(lbl_8034AD3C), item(0),
      left(-320), right(320), top(-240), bottom(240), hidden(false), enabled(true), task(this) {
    Agc* resource = activeMenu;
    icon = resource;
    group.resource = resource;
    animation.resource = resource;
    group.Select(0, 0);
    animation.Select(0);
    frame = 1;
    box.root = 1;
    SetWindowAnimationDuration(&box.timer, 100);
    box.alignment = 3;
    label.SetColors(labelBlack, labelWhite);
}

static inline void SetFrame(LabelFrame& frame, f32 x, f32 y, f32 width, f32 height, f32 depth) {
    frame.left = x;
    frame.top = y;
    frame.width = width;
    frame.height = height;
    frame.depth = depth;
    UpdateAgcWindowTransition(&frame);
}

void ClippedLabel::SetPosition(const Point* point) {
    if (flags & 1) {
        target.x = point->x;
        target.y = point->y;
        remaining.x = target.x - position.x;
        remaining.y = target.y - position.y;
    } else {
        position.x = point->x;
        position.y = point->y;
        RefreshPosition();
    }
    Point labelPosition;
    CalculateClippedLabelPosition(this, &labelPosition);
    SetFrame(box, labelPosition.x, labelPosition.y, GetClippedLabelWidth(this), GetClippedLabelHeight(this),
             GetClippedLabelDepth(this));
    label.SetPosition(&labelPosition);
}

extern "C" s32 GetClippedLabelWidth(ClippedLabel* self) {
    return CountMessageGlyphs(GetConstTextBufferData(&self->text)) * 16;
}

extern "C" s32 GetClippedLabelHeight(ClippedLabel*) {
    return 16;
}

extern "C" f32 GetClippedLabelDepth(ClippedLabel* self) {
    return self->labelDepth;
}

static inline void ClipVertical(ClippedLabel* self, Point* out) {
    if (out->y < self->top) {
        out->y = self->top;
    } else {
        s32 bottom = (s32)out->y + 48;
        if (bottom > self->bottom) {
            out->y -= bottom - self->bottom;
        }
    }
}

extern "C" void CalculateClippedLabelPosition(ClippedLabel* self, Point* out) {
    Point base;
    if (self->flags & 1) {
        base.x = self->target.x;
        base.y = self->target.y;
    } else {
        base.x = self->position.x;
        base.y = self->position.y;
    }
    s32 width = GetClippedLabelWidth(self);
    self->offset.x = -(width >> 1);
    self->offset.y = 52.0f;
    out->x = base.x + self->offset.x;
    out->y = base.y + self->offset.y;
    if (out->x < self->left) {
        out->x = self->left + 16;
    } else {
        s32 right = (s32)out->x + width;
        if (right > self->right) {
            out->x -= right - self->right;
        }
    }
    ClipVertical(self, out);
}

extern "C" s32 ShowClippedLabel(ClippedLabel* self) {
    Point position;
    CalculateClippedLabelPosition(self, &position);
    SetFrame(self->box, position.x, position.y, GetClippedLabelWidth(self), GetClippedLabelHeight(self),
             GetClippedLabelDepth(self));
    self->label.SetPosition(&position);
    self->label.SetDepth(-5.0f + self->labelDepth);
    OpenAgcWindowImmediately(&self->box);
    return 1;
}

extern "C" void FinishAgcResourceDraw(Agc*);

static inline void SetVector(Vec& out, const Vec& value) {
    out.x = value.x;
    out.y = value.y;
    out.z = value.z;
}

template <class T> static inline void DrawIcon(ConsoleItem* self, T& node) {
    if (self->active) {
        Vec zero = {0.0f, 0.0f, 0.0f};
        SetVector(node.rotation, zero);
        SetVector(node.scale, self->savedScale);
        node.SetAlphaOffset(0);
        node.Draw();
    }
    SetVector(node.rotation, self->rotation);
    SetVector(node.scale, self->scale);
    node.SetAlphaOffset((s16)self->alpha);
    node.Draw();
}

extern "C" void DrawConsoleItem(ConsoleItem* self) {
    if (self->icon) {
        if (self->frame) {
            self->animation.Update();
        }
        self->icon->ResetTexture();
        if (self->frame) {
            DrawIcon(self, self->animation);
        } else {
            DrawIcon(self, self->group);
        }
        FinishAgcResourceDraw(self->icon);
        if (self->first) {
            self->first->Draw();
        }
        if (self->second) {
            self->second->Draw();
        }
    }
}

#ifdef AWL_HOST
extern "C" NamedLabel* ConstructNamedLabel(NamedLabel* self) {
    return new (self) NamedLabel();
}
#endif

NamedLabel::~NamedLabel() {}

ClippedLabel::~ClippedLabel() {}

extern "C" {
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);

void FormatMenuTransactionCaption(NamedLabel* self) {
    MenuFormatter formatter;
    TemporaryMenuText format(GetMessageText(gMessageBank, 0x41, 0x2a));
    formatter.text[0] = GetTextBufferData(&self->name);
    formatter.numbers[0] = self->number;
    {
        TemporaryMenuText text(MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
        AssignTextBufferMessage(&self->text, FormatMessageIntoBuffer(&formatter, GetTextBufferData(&text), GetTextBufferData(&format)));
    }
    const u8* formatted = GetTextBufferData(&self->text);
    self->label.SetText(formatted);
}

void SetMenuSeasonLabel(CounterLabel* self, s32 count) {
    self->count = count;
    void* messages = gMessageBank;
    MenuFormatter formatter;
    TemporaryMenuText format, text;
    AssignTemporaryTextMessage(&format, GetMessageText(messages, 0x41, 0x2c));
    formatter.text[0] = GetMessageText(messages, 0x41, count);
    formatter.Format(self->text, format);
}

void SetMenuDayLabel(SplitLabel* self, u16 count) {
    void* messages = gMessageBank;
    MenuFormatter formatter;
    TemporaryMenuText format, text;
    self->count = count;
    AssignTemporaryTextMessage(&format, GetMessageText(messages, 0x41, 0x2d));
    formatter.numbers[0] = self->count + 1;
    formatter.Format(self->first.text, format);
    AssignTextBufferMessage(&self->second.text, GetMessageText(messages, 0x41, 0x2e));
}
}
