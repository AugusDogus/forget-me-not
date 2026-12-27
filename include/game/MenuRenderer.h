#ifndef GAME_MENU_RENDERER_H
#define GAME_MENU_RENDERER_H

#include "game/ConsoleItem.h"

// SetPosition updates the origin. Drawing text advances the cursor independently.
struct MenuRendererBase {
    virtual ~MenuRendererBase() {}

    Vec origin, cursor;
    f32 spacing;
    u32 defaultColor, outline, color;
    s32 column, count, line;
    f32 glyphWidth, glyphHeight;

    void SetDepth(f32 depth) {
        origin.z = depth;
    }

    void SetPosition(f32 x, f32 y) {
        origin.x = x;
        origin.y = y;
    }
};

struct MenuRenderer : MenuRendererBase {
    MenuRenderer(s32 font, u32 color, u32 outline);
    MenuRenderer(s32 font, f32 x, f32 y, f32 z, f32 spacing, u32 color, u32 outline);
    virtual ~MenuRenderer() {}

    s32 defaultFont, font;
    f32 advance;
};

struct LabelFrame {
    enum State { Opening, Closing, Open, Closed };

    struct Timer {
        u32 current, end, start, duration;
    };

    LabelFrame(f32 left, f32 top, f32 width, f32 height, f32 depth,
               s32 color, s32 root, s32 state, s32 duration, u8 alignment);
    virtual ~LabelFrame() {}
    virtual void Draw(Agc*);

    void Set(f32 x, f32 y, f32 w, f32 h, f32 z, s32 type) {
        left = x;
        top = y;
        width = w;
        height = h;
        depth = z;
        root = type;
    }

    f32 left, top, width, height, depth;
    u32 color, root;
    State state;
    u8 alignment;
    bool visible;
    Timer timer;
};

struct MenuTextBuffer {
    MenuTextBuffer();
    virtual ~MenuTextBuffer();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);

    u32 capacity;
    u8* data;
};

struct TemporaryMenuText : MenuTextBuffer {
    TemporaryMenuText();
    explicit TemporaryMenuText(u32);
    explicit TemporaryMenuText(const u8*);
    virtual ~TemporaryMenuText();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
};

struct MenuFormatter {
    MenuFormatter();
    virtual ~MenuFormatter() {}

    const u8* text[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 flags;

    u8* Format(MenuTextBuffer& output, const MenuTextBuffer& format);
};

extern "C" {
u8* GetTextBufferData(const MenuTextBuffer*);
const u8* GetConstTextBufferData(const MenuTextBuffer*);
MenuTextBuffer* AssignTextBufferMessage(MenuTextBuffer*, const u8* message);
TemporaryMenuText* AssignTemporaryTextMessage(TemporaryMenuText*, const u8* message);
void ClearTextBuffer(MenuTextBuffer*);
void ReserveTextBuffer(MenuTextBuffer*, u32 size);
MenuTextBuffer* CopyTextBuffer(MenuTextBuffer*, const MenuTextBuffer*);
MenuTextBuffer* FormatMenuItemName(MenuTextBuffer*, s32 item);
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8* format);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8* output, const u8* format);
}

inline u8* MenuFormatter::Format(MenuTextBuffer& output, const MenuTextBuffer& format) {
    ReserveTextBuffer(&output, MeasureFormattedMessageBytes(this, GetTextBufferData(&format)));
    return FormatMessageIntoBuffer(this, GetTextBufferData(&output), GetTextBufferData(&format));
}

template <class T, int Pass = 0> struct MenuDrawTask : DrawTask {
    explicit MenuDrawTask(T* value) : owner(value) {}

    T* owner;
    virtual s32 Draw(u32);
};

struct MenuTextLabel : ConsoleElement {
    MenuTextLabel(s32 font);
    virtual ~MenuTextLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass();
    virtual void Render();
    virtual void Draw();
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    void SetColors(u32 foreground, u32 background) {
        renderer.defaultColor = foreground;
        renderer.color = foreground;
        renderer.outline = background;
    }

    void SetText(const u8* value) {
        if (value) {
            AssignTextBufferMessage(&text, value);
        }
    }

    Point position, offset;
    f32 depth;
    s32 width, height;
    MenuTextBuffer text;
    MenuRenderer renderer;
    MenuDrawTask<MenuTextLabel> task;
};

extern "C" {
extern Point defaultMenuLabelPosition, defaultMenuLabelOffset;
extern const u32 labelWhite, labelBlack, labelTransparent;
}

inline void GetMenuFontSize(s32 font, s32& width, s32& height) {
    switch (font) {
    case 3:
        width = 16;
        height = 32;
        break;
    case 2:
        width = 12;
        height = 24;
        break;
    case 0:
        width = 24;
        height = 24;
        break;
    default:
        width = 16;
        height = 16;
        break;
    }
}

struct ClippedLabel : ConsoleItem {
    ClippedLabel();
    virtual ~ClippedLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* FramePass();
    virtual const u8* FormatText();
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    MenuTextBuffer text;
    MenuTextLabel label;
    LabelFrame box;
    Point offset;
    u32 data238;
    s32 item;
    f32 labelDepth;
    s32 left, right, top, bottom;
    bool hidden, enabled;
    MenuDrawTask<ClippedLabel> task;
};

struct NamedLabel : ClippedLabel {
    virtual ~NamedLabel();
    virtual const u8* FormatText();
    MenuTextBuffer name;
    u32 number;
};

#endif
