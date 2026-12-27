#ifndef GAME_MENU_COUNTERS_H
#define GAME_MENU_COUNTERS_H

#include "game/MenuRenderer.h"

struct CounterLabel : ConsoleElement {
    CounterLabel(s32 font);
    virtual ~CounterLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass() { return &task; }
    virtual void GetPosition(Point* point) { *point = position; }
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

struct LabelPart {
    LabelPart(s32 font) : renderer(font, labelWhite, labelTransparent) {}

    MenuTextBuffer text;
    MenuRenderer renderer;
    s32 width, height;
};

struct SplitLabel : ConsoleElement {
    SplitLabel(s32 firstFont, s32 secondFont);
    virtual ~SplitLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass() { return &task; }
    virtual void GetPosition(Point* point) { *point = position; }
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    LabelPart first, second;
    Point position;
    f32 depth;
    u16 count;
    MenuDrawTask<SplitLabel> task;
};

struct PairLabel : ConsoleElement {
    PairLabel(s32 font);
    virtual ~PairLabel();
    virtual bool Register(TaskManager*);
    virtual void GetPosition(Point* point) { *point = first.position; }
    virtual void SetPosition(const Point* point) { first.SetPosition(point); }
    virtual void SetDepth(f32);

    MenuTextLabel first, second;
    s32 digits, firstNumber, secondNumber;
};

struct MoneyCounter : ConsoleElement {
    MoneyCounter(s32 icon, f32 depth);
    virtual ~MoneyCounter();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass() { return &iconTask; }
    virtual DrawTask* TextPass() { return &textTask; }
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point* point) { *point = position; }
    virtual void SetDepth(f32);

    ConsoleIcon icon;
    MenuRenderer renderer;
    Point position;
    f32 depth;
    bool visible;
    s32 value, target, step, frames;
    s32 digits, format;
    MenuDrawTask<MoneyCounter> iconTask;
    MenuDrawTask<MoneyCounter, 1> textTask;
};

#ifdef AWL_HOST
struct NumberCounter : ConsoleElement {
    NumberCounter();
    virtual ~NumberCounter();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass() { return &iconTask; }
    virtual DrawTask* TextPass() { return &textTask; }
    virtual void SetPosition(const Point* point) {
        position = *point;
        renderer.SetPosition(point->x, point->y);
        if (icon) icon->SetPosition(point);
    }
    virtual void GetPosition(Point* point) { *point = position; }
    virtual void SetDepth(f32);

    MenuRenderer renderer;
    ConsoleItem* icon;
    Point position;
    f32 depth;
    s32 value, target, step, frames;
    MenuDrawTask<NumberCounter> iconTask;
    MenuDrawTask<NumberCounter, 1> textTask;
};
#endif
#endif
