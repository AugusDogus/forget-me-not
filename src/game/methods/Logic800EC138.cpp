#include "game/Agc.inl"
#include "game/ConsoleElement.h"

#ifdef AWL_HOST
#include "game/MenuTab.h"
#include "game/NumberPicker.h"
#else
template <class T, int Pass = 0> struct MenuDraw : DrawTask {
    MenuDraw(T* value) : owner(value) {}

    T* owner;
    virtual s32 Draw(u32);
};
#endif

extern "C" {
extern Point lbl_8034CE08;
extern Point lbl_8034CE10;
extern Point defaultMenuLabelPosition;
extern Point defaultMenuLabelOffset;
extern const u32 labelWhite, labelBlack, labelTransparent;
}

#ifndef AWL_HOST
struct MenuTab : ConsoleElement {
    MenuTab();
    virtual ~MenuTab();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    void Set(Agc* data, u32 root, u32 index);

    void SetSelected(bool value) {
        selected = value;
    }

    Point position;
    f32 depth;
    Agc* resource;
    AgcGroup group;
    u32 root, index;
    bool selected;
    MenuDraw<MenuTab> draw;
};
#endif

MenuTab::MenuTab()
    : position(lbl_8034CE08), depth(500.0f), resource(NULL), group(NULL), root(0), index(0),
      selected(false), draw(this) {}

MenuTab::~MenuTab() {}

#ifdef AWL_HOST
DrawTask* MenuTab::MarkerPass() { return &draw; }

void MenuTab::SetPosition(const Point* point) {
    position = *point;
    group.SetPosition(point->x, point->y);
}

void MenuTab::GetPosition(Point* point) { *point = position; }

void MenuTab::SetDepth(f32 value) {
    depth = value;
    group.position.z = value;
}
#endif

void MenuTab::Set(Agc* data, u32 rootId, u32 indexId) {
    resource = data;
    group.resource = data;
    root = rootId;
    index = indexId;
    AgcFrame frame(resource);
    frame.entry = frame.resource->Frame(root, index, 0);
    position.x = frame->x;
    position.y = frame->y;
    group.position.z = depth;
}

struct MenuTabSelector {
    virtual ~MenuTabSelector() {}

    MenuTab* tabs;
    u32 count;
    u32 index;
};

extern "C" void SelectMenuTab(MenuTabSelector* self, s32 index) {
    self->index = (self->count + index % static_cast<s32>(self->count)) % self->count;
    for (u32 i = 0; i < self->count; ++i) {
        self->tabs[i].SetSelected(false);
    }
    self->tabs[self->index].SetSelected(true);
}

#ifdef AWL_HOST
NumberPicker::NumberPicker()
    : icon(NULL), up(1, NULL, 0, 0, 0, NULL), down(1, NULL, 0, 0, 0, NULL), label(3),
      position(lbl_8034CE10), depth(900.0f), width(0), current(0), maximum(0), minimum(0),
      digits(0), enabled(0), centered(false), showIcon(false), arrows(this), text(this) {
    SetupArrows();
    label.SetColors(labelWhite, labelBlack);
}

NumberPicker::~NumberPicker() {}

void NumberPicker::GetPosition(Point* output) { *output = position; }
DrawTask* NumberPicker::MarkerPass() { return &arrows; }
DrawTask* NumberPicker::TextPass() { return &text; }

// Other recovered menus import the picker constructor under this name.
struct MenuCursor : NumberPicker {
    MenuCursor();
    ~MenuCursor();
};

MenuCursor::MenuCursor() {}
MenuCursor::~MenuCursor() {}
#else
struct MenuText {
    MenuText();
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

struct MenuRendererBase {
    virtual ~MenuRendererBase() {}

    Point position;
    u8 data0C[0x14];
    u32 foreground, background, secondary;
    u8 data2C[0x20];
};

struct MenuRenderer : MenuRendererBase {
    MenuRenderer(s32 font, u32 foreground, u32 background);

    virtual ~MenuRenderer() {}
};

struct MenuCaption : ConsoleElement {
    MenuCaption()
        : position(defaultMenuLabelPosition), offset(defaultMenuLabelOffset), depth(500.0f),
          renderer(3, labelWhite, labelTransparent), task(this) {
        renderer.foreground = labelWhite;
        renderer.secondary = labelWhite;
        renderer.background = labelBlack;
        width = 16;
        height = 32;
    }

    virtual ~MenuCaption() {}

    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    Point position, offset;
    f32 depth;
    s32 width, height;
    MenuText text;
    MenuRenderer renderer;
    MenuDraw<MenuCaption> task;
};

struct MenuPicture {
    MenuPicture(Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
                void* target = NULL);
    ~MenuPicture();
    u8 data[0x154];
};

struct MenuArrow {
    MenuArrow(s32 type, Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
              void* target = NULL);
    ~MenuArrow();
    u8 data[0x190];
};

struct CursorRange {
    s32 value, maximum, minimum;

    CursorRange() {
        value = maximum = minimum = 0;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};

struct MenuCursor : ConsoleElement {
    MenuCursor();
    virtual ~MenuCursor();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual DrawTask* TextPass();
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    MenuPicture frame;
    MenuArrow left, right;
    MenuCaption caption;
    Point position;
    f32 depth;
    s32 field520;
    CursorRange range;
    s32 field530;
    bool active, repeat, pressed;
    MenuDraw<MenuCursor, 0> back;
    MenuDraw<MenuCursor, 1> front;
};

extern "C" {
void SetupNumberPickerArrows(MenuCursor*);
void SetNumberPickerTextColors(MenuCursor*, u32, u32);
}

MenuCursor::MenuCursor()
    : left(1), right(1), position(lbl_8034CE10), depth(900.0f), active(false), repeat(false),
      pressed(false), back(this), front(this) {
    SetupNumberPickerArrows(this);
    SetNumberPickerTextColors(this, labelWhite, labelBlack);
}

MenuCursor::~MenuCursor() {}
#endif
