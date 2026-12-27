#include "dolphin/mtx.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/MenuIcon.h"

extern "C" {
extern Point lbl_8034CE00;
extern Vec lbl_80251560, lbl_8025156C;
}

MenuIcon::MenuIcon()
    : background(8, 500.0f), overlay(1, 500.0f), renderer(1, labelWhite, labelTransparent),
      position(lbl_8034CE00), rotation(lbl_80251560), depth(500.0f), model(NULL), resource(NULL),
      group(NULL), animation(NULL), scale(1.0f), target(1.0f), step(0.0f), timer(0),
      spin(lbl_8025156C), item(0), actor(-1), count(0), enlarged(false), spinning(false),
      selected(false), showOverlay(false), hasIcon(false), animated(false), showBackground(true),
      back(this), label(this), front(this) {
    renderer.defaultColor = renderer.color = labelBlack;
    renderer.outline = labelWhite;
}

void MenuIcon::GetPosition(Point* point) {
    *point = position;
}
#endif

namespace MenuText {

#ifndef AWL_HOST
struct Point {
    f32 x, y;
};
#endif

struct Widget : VirtualPrefix<4> {
    virtual void SetPosition(const Point&) = 0;
    virtual void GetPosition(Point&) = 0;
    virtual void SetDepth(f32) = 0;
    virtual void SetMode(s32);
    virtual bool Update(TaskManager*);
    virtual DrawTask* GetPass0();
    virtual DrawTask* GetPass1();
    virtual DrawTask* GetPass2();
    virtual DrawTask* GetPass3();
    virtual DrawTask* GetPass4();
    virtual DrawTask* GetPass5();
};

struct Layer {
    Layer(s32 count, f32 depth);
    virtual ~Layer();
    u8 data[0x98];
};

struct Message {
    Message();
    virtual ~Message();
    u32 size;
    u8* data;
};

struct Style {
    Style(s32 mode, u32 color, u32 background);
    virtual ~Style();
    u8 data[0x48];
};

struct Panel;

template <int Pass> struct LayerTask : DrawTask {
    LayerTask(Panel* owner) : panel(owner) {}

    virtual s32 Draw(u32 events);
    Panel* panel;
};

struct Panel : Widget {
    Panel(f32 depth);
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);
    virtual void SetMode(s32);
    virtual bool Update(TaskManager*);
    virtual DrawTask* GetPass2();
    virtual DrawTask* GetPass3();
    virtual DrawTask* GetPass4();
    virtual ~Panel();

    void ApplyDepth() {
        SetDepth(depth);
    }

    Layer text, background;
    Message message, caption;
    Style style;
    Point position;
    Vec offset;
    f32 depth;
    void* resources;
    s32 field1C0, field1C4, field1C8;
    f32 scale, targetScale, scaleStep;
    s32 scaleFrames;
    Vec targetOffset;
    s32 field1E8, field1EC, field1F0;
    bool flag1F4, flag1F5, flag1F6, flag1F7, flag1F8, flag1F9, flag1FA;
    LayerTask<2> pass2;
    LayerTask<3> pass3;
    LayerTask<4> pass4;
};

extern "C" {
extern const u32 labelWhite, labelBlack, labelTransparent;
extern Point lbl_8034CE00;
extern Vec lbl_80251560, lbl_8025156C;
void SetMenuPanelTextColors(Panel*, u32, u32);
}

Panel::Panel(f32 z)
    : text(8, z), background(1, z), style(1, labelWhite, labelTransparent), position(lbl_8034CE00),
      offset(lbl_80251560), depth(z), resources(NULL), field1C0(0), field1C4(0), field1C8(0),
      scale(1.0f), targetScale(1.0f), scaleStep(0.0f), scaleFrames(0), targetOffset(lbl_8025156C),
      field1E8(0), field1EC(-1), field1F0(0), flag1F4(false), flag1F5(false), flag1F6(false),
      flag1F7(false), flag1F8(false), flag1F9(false), flag1FA(true), pass2(this), pass3(this),
      pass4(this) {
    ApplyDepth();
    SetMenuPanelTextColors(this, labelBlack, labelWhite);
}

} // namespace MenuText
