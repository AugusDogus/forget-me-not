#include "game/ConsoleIcon.h"
#include "game/MenuRenderer.h"

struct Spinner;
struct ListMenu;

extern "C" {
extern Point lbl_8034CE48, lbl_8034CE50, lbl_8034CE58, lbl_8034CE60, lbl_8034CE68;
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
s32 CountMessageGlyphs(const u8*);
void SetSpinnerTextColors(Spinner*, u32, u32);
void SetListMenuLabelColors(ListMenu*, u32, u32);
void SetListMenuDetailColors(ListMenu*, u32, u32);
void SetListMenuSuffixColors(ListMenu*, u32, u32);
}

struct Spinner : ConsoleElement {
    Spinner();
    virtual ~Spinner();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);
    DrawTask* MarkerPass();
    DrawTask* TextPass();
    void SetOptions(MenuTextBuffer*, s32);

    Point position;
    f32 depth;
    s32 width;
    MenuTextBuffer* options;
    s32 count, selected;
    Overlay up, down;
    MenuRenderer renderer;
    bool enabled;
    MenuDrawTask<Spinner, 0> arrows;
    MenuDrawTask<Spinner, 1> label;
};

Spinner::Spinner()
    : position(lbl_8034CE48), depth(900.0f), options(NULL), count(0), selected(0), up(10, 900.0f),
      down(11, 900.0f), renderer(0, labelWhite, labelTransparent), enabled(false), arrows(this),
      label(this) {
    SetSpinnerTextColors(this, labelWhite, labelBlack);
}

Spinner::~Spinner() {}

void Spinner::SetPosition(const Point* point) {
    position.x = point->x;
    position.y = point->y;
    Point top = lbl_8034CE50;
    top.x = position.x + width / 2;
    top.y = position.y;
    up.SetPosition(&top);
    Point bottom = lbl_8034CE58;
    bottom.x = position.x + width / 2;
    bottom.y = 24.0f + position.y;
    down.SetPosition(&bottom);
}

void Spinner::SetOptions(MenuTextBuffer* values, s32 length) {
    options = values;
    count = length;
    s32 widest = 0;
    for (s32 i = 0; i < length; ++i) {
        s32 size = CountMessageGlyphs(GetTextBufferData(&options[i])) * 24;
        if (size > widest) {
            widest = size;
        }
    }
    width = widest;
}

inline MenuTextLabel::MenuTextLabel(s32 font)
    : position(defaultMenuLabelPosition), offset(defaultMenuLabelOffset), depth(500.0f),
      renderer(font, labelWhite, labelTransparent), task(this) {
    SetColors(labelWhite, labelBlack);
    GetMenuFontSize(font, width, height);
}

inline MenuTextLabel::~MenuTextLabel() {}

struct ListMenu : ConsoleElement {
    ListMenu();
    virtual ~ListMenu();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    bool Register(TaskManager*);
    DrawTask* FramePass();
    DrawTask* MarkerPass();
    DrawTask* TextPass();

    void Center();
    void MeasureColumns();
    void Layout();
    void DrawLabels();

    LabelFrame box;
    ConsoleIcon marker;
    MenuTextLabel label, detail, suffix;
    Point position, offset;
    f32 depth;
    s32 width, height;
    s32 firstWidth, totalWidth;
    MenuTextBuffer* values;
    MenuTextBuffer* details;
    s32 count, selected;
    bool active, hasValues, hasDetails, showMarker, showFrame, flag;
    MenuDrawTask<ListMenu, 0> frameTask;
    MenuDrawTask<ListMenu, 1> markerTask;
    MenuDrawTask<ListMenu, 2> textTask;
};

ListMenu::ListMenu()
    : box(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1, 0, LabelFrame::Closed, 0x100, 0x33), marker(0, 660.0f), label(0),
      detail(3), suffix(0), position(lbl_8034CE60), offset(lbl_8034CE68), depth(900.0f), width(0),
      height(0), values(NULL), details(NULL), count(0), selected(0), active(false),
      hasValues(false), hasDetails(false), showMarker(true), showFrame(true), flag(false),
      frameTask(this), markerTask(this), textTask(this) {
    suffix.SetText(GetMessageText(gMessageBank, 65, 54));
    SetListMenuLabelColors(this, labelBlack, labelWhite);
    SetListMenuDetailColors(this, labelBlack, labelWhite);
    SetListMenuSuffixColors(this, labelBlack, labelWhite);
}

ListMenu::~ListMenu() {}

void ListMenu::Center() {
    s32 x = width >> 1;
    s32 y = height >> 1;
    position.x = -x;
    position.y = -y;
    Layout();
}

void ListMenu::MeasureColumns() {
    s32 size;
    s32 first = 0;
    s32 total = 0;
    s32 rows = count;
    for (s32 i = 0; i < rows; ++i) {
        size = (CountMessageGlyphs(GetTextBufferData(&values[i])) + 1) * 24;
        if (first < size) {
            first = size;
        }
        s32 both = size + CountMessageGlyphs(GetTextBufferData(&details[i])) * 16;
        if (total < both) {
            total = both;
        }
    }
    firstWidth = first;
    totalWidth = total;
}

static inline s32 MeasureWidth(ListMenu* menu) {
    if (!menu->hasValues) {
        return 0;
    }
    s32 first;
    s32 widest = 0;
    s32 i;
    for (i = 0; i < menu->count; ++i) {
        first = CountMessageGlyphs(GetTextBufferData(&menu->values[i])) * 24;
        s32 second, gap;
        if (menu->hasDetails) {
            second = CountMessageGlyphs(GetTextBufferData(&menu->details[i])) * 16;
            gap = 48;
        } else {
            second = 0;
            gap = 0;
        }
        s32 size = second + gap;
        size = first + size;
        if (widest < size) {
            widest = size;
        }
    }
    return widest;
}

static inline s32 MeasureHeight(ListMenu* menu) {
    if (!menu->hasValues) {
        return 0;
    }
    if (menu->hasDetails) {
        return menu->count * 32;
    }
    return menu->count * 24;
}

void ListMenu::Layout() {
    if (hasValues) {
        width = MeasureWidth(this);
        height = MeasureHeight(this);
        box.Set(position.x + offset.x, position.y + offset.y, width, height, depth, 0);
    }
}

void ListMenu::DrawLabels() {
    if (active && hasValues && count > 0 && box.state == LabelFrame::Open) {
        s32 line, padding;
        if (hasDetails) {
            line = 32;
            padding = 4;
        } else {
            line = 24;
            padding = 0;
        }
        Point point;
        for (s32 i = 0; i < count; ++i) {
            const u8* text = GetTextBufferData(&values[i]);
            if (text) {
                AssignTextBufferMessage(&label.text, text);
            }
            point.x = position.x + offset.x;
            point.y = padding + (position.y + offset.y + i * line);
            label.SetPosition(&point);
            label.Draw();
        }
        if (hasDetails) {
            for (s32 i = 0; i < count; ++i) {
                const u8* text = GetTextBufferData(&details[i]);
                if (text) {
                    AssignTextBufferMessage(&detail.text, text);
                }
                point.x = firstWidth + (position.x + offset.x);
                point.y = position.y + offset.y + i * line;
                detail.SetPosition(&point);
                detail.Draw();
                point.x = totalWidth + (position.x + offset.x);
                point.y = 8.0f + (position.y + offset.y + i * line);
                suffix.SetPosition(&point);
                suffix.Draw();
            }
        }
    }
}

template <> s32 MenuDrawTask<ListMenu, 1>::Draw(u32) {
    ListMenu* menu = owner;
    if (menu->active && menu->hasValues && menu->showMarker && menu->count > 0) {
        s32 line = 24;
        s32 selected = menu->selected;
        if (menu->hasDetails) {
            line = 32;
        }
        Point point;
        point.x = menu->position.x + menu->offset.x;
        point.y = (line >> 1) + (menu->position.y + menu->offset.y + line * selected);
        menu->marker.SetPosition(&point);
        menu->marker.Draw();
    }
    return 0;
}
