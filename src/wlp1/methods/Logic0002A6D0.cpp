#include "game/FrameSelection.h"
#include "wlp1/ToolShelf.h"

#ifndef AWL_HOST
struct ShelfFrame : ShelfFrameData {
    enum { FirstTool = 2, FirstArrow = FirstTool + ToolRack::Count, FirstTab = FirstArrow + 2 };

    ShelfFrame() : ShelfFrameData(&toolShelfGraphics) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation.x = angles.x;
        rotation.y = angles.y;
        rotation.z = angles.z;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~ShelfFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, Point& point) {
        SelectFrame_Wlp1_2BD74(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};
#endif

extern "C" void PositionToolShelfContents(ToolShelf* self, f32 scroll) {
    ShelfFrame frame;
    Point point;
    Point base;
    s32 x = scroll;
    base.x = -320 - x;
    base.y = -240.0f;
    self->backgrounds[0].SetPosition(&base);
    point.x = 320 - x;
    point.y = -240.0f;
    self->backgrounds[1].SetPosition(&point);
    for (s32 i = 0; i < ToolRack::Count; i++) {
        frame.Position(i + ShelfFrame::FirstTool, point);
        point.x += base.x;
        point.y += base.y;
        self->tools[i].SetPosition(&point);
    }
}
