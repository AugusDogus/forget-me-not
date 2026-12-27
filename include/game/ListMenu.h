#ifndef GAME_LIST_MENU_H
#define GAME_LIST_MENU_H

#include "game/ConsoleIcon.h"
#include "game/MenuRenderer.h"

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

#ifdef AWL_HOST
    void SetLabelDepths(f32 value) {
        label.SetDepth(value);
        detail.SetDepth(value);
        suffix.SetDepth(value);
    }
#endif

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

#ifdef AWL_HOST
extern "C" {
void SetListMenuLabelColors(ListMenu*, u32, u32);
void SetListMenuDetailColors(ListMenu*, u32, u32);
void SetListMenuSuffixColors(ListMenu*, u32, u32);
void SetListMenuEntries(ListMenu*, MenuTextBuffer* values, MenuTextBuffer* details, s32 count);
void SetListMenuOffset(ListMenu*, f32 x, f32 y);
void SetListMenuOverlayDepths(ListMenu*);
ListMenu* SetListMenuSelection(ListMenu*, s32 selection);
u32 GetListMenuSelection(const ListMenu*);
void OpenListMenu(ListMenu*);
void CloseListMenu(ListMenu*);
s32 HandleListMenuInput(ListMenu*, u32 repeat, u32 pressed);
}
#endif

#endif
