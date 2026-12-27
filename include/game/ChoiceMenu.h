#ifndef GAME_CHOICE_MENU_H
#define GAME_CHOICE_MENU_H

#include "game/Agc.h"
#include "game/MenuAnchor.h"

struct MenuFrame {
    MenuFrame(s32, s32, s32, s32, s32, f32, f32, f32, f32, f32);

    virtual ~MenuFrame() {}
    virtual void Draw(Agc* atlas);

    f32 x, y, width, height;
#ifdef AWL_HOST
    f32 depth;
    u32 color, root;
    enum State { Opening, Closing, Open, Closed };
    State state;
    u8 alignment;
    bool visible;
    u32 current, end, start, duration;
#else
    u8 fields14[0x25 - 0x14];
    u8 visible;
    u8 fields26[0x38 - 0x26];
#endif
};

struct MenuPanel : MenuFrame {
    MenuPanel(s32 type, s32 kind, f32 width, f32 height)
        : MenuFrame(-1, type, 3, 0, 0, 0.0f, 0.0f, width, height, 0.8f), style(kind) {}

    virtual ~MenuPanel() {}

    s32 style;
};

struct StandardMenuPanel : MenuPanel {
    StandardMenuPanel(f32 width = 0.0f, f32 height = 0.0f) : MenuPanel(5, 0, width, height) {}

    virtual ~StandardMenuPanel() {}
};

struct AlternateMenuPanel : MenuPanel {
    AlternateMenuPanel() : MenuPanel(0, 1, 0.0f, 0.0f) {}

    virtual ~AlternateMenuPanel() {}
};

struct MenuLine {
    MenuLine();
    virtual ~MenuLine();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
    MenuLine& operator=(const MenuLine&);
    u32 capacity;
    u8* data;
};

struct MenuMarker {
    MenuMarker(s32, f32);
    virtual void Draw();
    virtual void Move(const MenuPoint& point);
    virtual void GetPosition(MenuPoint& point);
    virtual void SetDepth(f32 depth);
    virtual void SetScale(f32 scale);
    virtual void SetScale(f32 x, f32 y);
    virtual void SetFlag(u8 flag);
    virtual void Select(s32 index);
    virtual void GetOffset(MenuPoint& point);
    virtual u8 RootIndex();
    virtual u8 GroupIndex();

    s32 index;
    f32 depth;
    u8 flag;
    AgcGroup group;
    AgcAnimation animation;
};

#ifdef AWL_HOST
struct ChoiceMenu;
struct ChoiceState {
    enum Phase { Idle, Opening, Active, Closing };
    void (*update)(ChoiceMenu*);
    void (*draw)(ChoiceMenu*);
};
extern const ChoiceState choiceMenuStateHandlers[];
#endif

struct ChoiceMenu {
    ChoiceMenu();
    virtual ~ChoiceMenu();
    s32 result;
    MenuPoint position;
    MenuLine text;
    MenuPanel* panel;
    u32 color, shadow;
    s32 selected, count;
    u8 cancel;
#ifdef AWL_HOST
    const ChoiceState* state;
    bool IsIdle() const { return state == choiceMenuStateHandlers; }
#else
    u8* state;
#endif
    MenuMarker cursor;
    StandardMenuPanel standard;
    AlternateMenuPanel alternate;
};

#endif
