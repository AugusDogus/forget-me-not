#ifndef GAME_SPINNER_H
#define GAME_SPINNER_H

#include "game/MenuRenderer.h"

struct Spinner : ConsoleElement {
    Spinner();
    virtual ~Spinner();
    void SetPosition(const Point*);
#ifdef AWL_HOST
    void GetPosition(Point* point) { *point = position; }
#else
    void GetPosition(Point*);
#endif
    void SetDepth(f32);
    bool Register(TaskManager*);
#ifdef AWL_HOST
    DrawTask* MarkerPass() { return &arrows; }
    DrawTask* TextPass() { return &label; }
#else
    DrawTask* MarkerPass();
    DrawTask* TextPass();
#endif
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

#endif
