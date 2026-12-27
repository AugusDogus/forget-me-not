#ifndef GAME_NUMBER_PICKER_H
#define GAME_NUMBER_PICKER_H

#include "game/IconElement.h"

struct NumberPicker : ConsoleElement {
    NumberPicker();
    virtual ~NumberPicker();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual DrawTask* TextPass();

    void SetupArrows();
    void SetRange(s32 first, s32 second, s32 value);
    s32 Update(u32 repeat, u32 pressed);
    void Refresh();
    void Move(s32 delta);

    ConsoleItem icon;
    IconElement up, down;
    MenuTextLabel label;
    Point position;
    f32 depth;
    s32 width, current, maximum, minimum, digits;
    u8 enabled;
    bool centered, showIcon;
    MenuDrawTask<NumberPicker> arrows;
    MenuDrawTask<NumberPicker, 1> text;
};

extern "C" void SetNumberPickerIcon(NumberPicker*, Agc*, u16 root, u16 group, u8 frame);

#endif
