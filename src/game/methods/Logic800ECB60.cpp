#include "game/ConsoleItem.h"

#ifdef AWL_HOST
#include "game/NumberPicker.h"
#include "game/SoundPlayback.h"
typedef TemporaryMenuText TemporaryText;
#else
template <class T, int pass> struct MenuDrawTask : DrawTask {
    explicit MenuDrawTask(T* value) : owner(value) {}

    T* owner;
    virtual s32 Draw(u32);
};

struct MenuText {
    MenuText();
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

struct MenuRendererBase {
    virtual ~MenuRendererBase() {}

    Point position;
    u8 data0c[0x14];
    u32 foreground, background, secondary;
    u8 data2c[0x20];
};

struct MenuRenderer : MenuRendererBase {
    MenuRenderer(s32 font, u32 foreground, u32 background);

    virtual ~MenuRenderer() {}
};

struct MenuFormatter {
    MenuFormatter();

    virtual ~MenuFormatter() {}

    const u8* text[8];
    u32 numbers[8];
    u8 data44[0x24];
};

struct TemporaryText : MenuText {
    TemporaryText();
    explicit TemporaryText(u32);
    explicit TemporaryText(const u8*);
    virtual ~TemporaryText();
};
#endif

extern "C" {
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
#ifndef AWL_HOST
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8*);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8*, const u8*);
u8* GetTextBufferData(const MenuText*);
MenuText* AssignTextBufferMessage(MenuText*, const u8*);
void ReserveTextBuffer(MenuText*, u32);
TemporaryText* AssignTemporaryTextMessage(TemporaryText*, const u8*);
#endif

u8* WriteMessageNumber(u8*, s32);
#ifndef AWL_HOST
extern u8* gSoundManager;
s32 PlaySoundEffect(u8*, s32, s32);
#endif
extern Point lbl_8034CE18, lbl_8034CE20, lbl_8034CE28, lbl_8034CE30, lbl_8034CE38, lbl_8034CE40;
extern const u32 consoleFadeFlag;
extern Agc* activeMenu;
extern AgcKey consoleIconKeys[];
}

#ifndef AWL_HOST
struct Label : ConsoleElement {
    Label(s32 font);
    virtual ~Label();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);
    DrawTask* TextPass();
    virtual void Render();
    virtual void Draw();

    void SetText(const u8* value) {
        if (value) {
            AssignTextBufferMessage(&text, value);
        }
    }

    Point position, offset;
    f32 depth;
    s32 width, height;
    MenuText text;
    MenuRenderer renderer;
    MenuDrawTask<Label, 0> task;
};

inline void ConsoleItem::Fade(s32 frames, f32 start, f32 end) {
    flags |= consoleFadeFlag;
    alpha = start;
    alphaStep = (end - start) / frames;
    fadeCounter = frames;
    active = false;
    fading = true;
    fadeFrames = frames;
    startAlpha = start;
    finalAlpha = end;
    fadeMode = false;
}

struct MenuArrow : ConsoleElement {
    MenuArrow(s32, Agc*, u16, u16, u8, AgcFrame*);
    virtual ~MenuArrow();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);
    DrawTask* MarkerPass();

    ConsoleItem item;
    Point position;
    f32 depth;
    s32 frames, speed;
    bool fadeOut, visible, steady;
    MenuDrawTask<MenuArrow, 0> task;

    void SetIcon(const AgcKey& key);

    void Blink() {
        fadeOut = true;
        frames = 30 / speed;
        if (!steady) {
            if (fadeOut) {
                item.Fade(frames, 0.0f, -255.0f);
            } else {
                item.Fade(frames, -255.0f, 0.0f);
            }
        }
    }
};

extern "C" void ConfigureIconElement(MenuArrow*, Agc*, u16, u16, u8, AgcFrame*);

inline void MenuArrow::SetIcon(const AgcKey& key) {
    u8 root = key.root;
    u8 group = key.group;
    u8 frame = key.frame;
    ConfigureIconElement(this, activeMenu, root, group, frame, NULL);
}

struct NumberPicker : ConsoleElement {
    NumberPicker();
    virtual ~NumberPicker();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);
    DrawTask* MarkerPass();
    DrawTask* TextPass();

    ConsoleItem icon;
    MenuArrow up, down;
    Label label;
    Point position;
    f32 depth;
    s32 width, current, maximum, minimum, digits;
    u8 enabled;
    bool centered, showIcon;
    MenuDrawTask<NumberPicker, 0> arrows;
    MenuDrawTask<NumberPicker, 1> text;

    void SetupArrows();
    void SetRange(s32, s32, s32);
    s32 Update(u32, u32);
    void Refresh();

    void Move(s32 delta) {
#else
void NumberPicker::Move(s32 delta) {
#endif
        if (delta < 0) {
            delta = -delta;
            if (minimum + delta <= current) {
                current -= delta;
            } else {
                current = minimum;
            }
        } else {
            if (maximum - current >= delta) {
                current += delta;
            } else {
                current = maximum;
            }
        }
    }
#ifdef AWL_HOST
extern "C" void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
extern "C" void StartMenuArrowFade(IconElement*);

static void SetupPickerArrow(IconElement& arrow, const AgcKey& key, f32 depth) {
    ConfigureIconElement(&arrow, activeMenu, key.root, key.group, key.frame, NULL);
    arrow.SetDepth(depth);
    arrow.fadeOut = true;
    arrow.frames = 30 / arrow.speed;
    StartMenuArrowFade(&arrow);
}

void NumberPicker::SetupArrows() {
    SetupPickerArrow(up, consoleIconKeys[10], depth);
    SetupPickerArrow(down, consoleIconKeys[11], depth);
}
#else
};

void NumberPicker::SetupArrows() {
    up.SetIcon(consoleIconKeys[10]);
    up.SetDepth(depth);
    up.Blink();
    down.SetIcon(consoleIconKeys[11]);
    down.SetDepth(depth);
    down.Blink();
}
#endif

void NumberPicker::SetRange(s32 first, s32 second, s32 value) {
    if (second < first) {
        minimum = second;
        maximum = first;
    } else {
        minimum = first;
        maximum = second;
    }
    current = value;
    if (current < minimum) {
        current = minimum;
    } else if (maximum < current) {
        current = maximum;
    }
    digits = 2;
    width = digits * 16;
    SetPosition(&position);
}

void NumberPicker::SetPosition(const Point* point) {
    position.x = point->x;
    position.y = point->y;
    s32 halfHeight = 16;
    s32 half = width / 2;
    if (centered) {
        Point origin = lbl_8034CE18;
        origin.x = point->x + (-16 - half);
        origin.y = point->y - halfHeight;
        label.SetPosition(&origin);
        Point top = lbl_8034CE20;
        top.x = point->x;
        top.y = point->y - halfHeight - 4.0f;
        up.SetPosition(&top);
        Point bottom = lbl_8034CE28;
        bottom.x = point->x;
        bottom.y = 4.0f + (point->y + halfHeight);
        down.SetPosition(&bottom);
        if (showIcon) {
            icon.SetPosition(point);
        }
    } else {
        Point origin = lbl_8034CE30;
        origin.x = point->x + -halfHeight;
        origin.y = point->y;
        label.SetPosition(&origin);
        Point top = lbl_8034CE38;
        top.x = point->x + half;
        top.y = point->y - 4.0f;
        up.SetPosition(&top);
        Point bottom = lbl_8034CE40;
        bottom.x = point->x + half;
        bottom.y = 4.0f + (32.0f + point->y);
        down.SetPosition(&bottom);
        if (showIcon) {
            icon.SetPosition(point);
        }
    }
}

s32 NumberPicker::Update(u32 repeat, u32 pressed) {
    s32 result = 0;
    if (enabled == 1) {
        if (pressed & 0x100) {
            result = 3;
            enabled = 0;
            PlaySoundEffect(gSoundManager, 3, 0);
        } else if (pressed & 0x200) {
            result = 4;
            enabled = 0;
            PlaySoundEffect(gSoundManager, 2, 0);
        } else {
            if ((repeat & 0x10000) || (repeat & 8)) {
                Move(1);
                result = 2;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                Move(-1);
                result = 2;
            } else if ((repeat & 0x40000) || (repeat & 1)) {
                Move(10);
                result = 2;
            } else if ((repeat & 0x80000) || (repeat & 2)) {
                Move(-10);
                result = 2;
            } else {
                result = 1;
            }
            if (result == 2) {
                PlaySoundEffect(gSoundManager, 1, 0);
            }
        }
        Refresh();
    }
    return result;
}

void NumberPicker::Refresh() {
    if (enabled == 1) {
        if (digits <= 2) {
            void* messages = gMessageBank;
            MenuFormatter formatter;
            TemporaryText format, output;
            AssignTemporaryTextMessage(&format, GetMessageText(messages, 0x41, 0x33));
            formatter.numbers[0] = current;
            ReserveTextBuffer(&output, MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
            label.SetText(FormatMessageIntoBuffer(&formatter, GetTextBufferData(&output), GetTextBufferData(&format)));
        } else {
            u8 buffer[0x80];
            label.SetText(WriteMessageNumber(buffer, current));
        }
        SetPosition(&position);
        SetDepth(depth);
    }
}
