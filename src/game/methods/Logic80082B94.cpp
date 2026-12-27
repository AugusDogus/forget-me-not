#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/FrameEvents.h"
#include "game/SlotDisplay.h"
#include "game/TaskCallbacks.inl"

namespace SlotDisplay {
extern "C" {
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void RefreshCommandSlotIcons(Screen*);
void AdvanceCommandSlotAnimations(Screen*);
void DrawCommandSlots(Screen*);
void SetClockLabelTime(ClockLabel*, const GameTime*);
}
#else
namespace SlotDisplay {
struct Point {
    f32 x, y;
};

#include "game/AgcElement.h"

struct Widget {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);
};

struct Sprite : Widget {
    Sprite(Agc* resource = NULL, u16 root = 0, u16 group = 0, u8 frame = 0, Frame* parent = NULL);
    virtual ~Sprite();
    void Load(Agc*, u16 root, u16 group, u8 frame, Frame* parent);
    u8 data[0x154 - 8];
};

struct Clock : Widget {
    Clock(s32, s32);
    virtual ~Clock();
    void SetFirst(const Point&);
    void SetSecond(const Point&);
    void SetThird(const Point&);
    u8 data[0x210 - 8];
};

struct Screen : Task {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 Draw(u32 events);
    void Initialize();
    void Refresh();

    s32 slots[5];
    s32 previous[5];
    Sprite frames[4];
    Sprite icons[4];
    Sprite selection;
    Sprite cursor;
    Sprite background;
    Sprite foreground;
    Clock clock;
    bool active;
    Agc* resource;
};
#endif

extern "C" {
Agc* GetOperationGuideGraphics();
extern const Point firstClockPosition = {166.0f, -122.0f};
extern const Point secondClockPosition = {206.0f, -126.0f};
extern const Point thirdClockPosition = {246.0f, -126.0f};
}

#ifdef AWL_HOST
Screen::Screen()
    : selection(0), lastSelection(0), clock(1, 2), showSelection(false),
      resource(GetOperationGuideGraphics()) {
    for (s32 i = 0; i < 4; ++i) {
#else
Screen::Screen() : clock(1, 2), active(false), resource(GetOperationGuideGraphics()) {
    for (s32 i = 0; i < 5; ++i) {
#endif
        slots[i] = 0;
        previous[i] = 0;
    }
    Initialize();
}

Screen::~Screen() {}

#ifdef AWL_HOST
void Screen::Refresh() {
    RefreshCommandSlotIcons(this);
}

s32 Screen::BeginUpdate(u32) {
    AdvanceCommandSlotAnimations(this);
    SetClockLabelTime(&clock, gClock);
    DrawCommandSlots(this);
    return 0;
}

extern "C" s32 UpdateCommandSlotDisplay(Screen* screen) {
    return screen->BeginUpdate(0);
}
#endif

void Screen::Initialize() {
#ifdef AWL_HOST
    AgcFrame frame(resource);
    ConfigureConsoleItem(&border, resource, 4, 0, 0, &frame);
    border.SetDepth(0.5f);
    ConfigureConsoleItem(&selectionBorder, resource, 4, 1, 0, &frame);
    selectionBorder.SetDepth(0.5f);
    for (s32 i = 0; i < 4; ++i) {
        ConfigureConsoleItem(&buttons[i], resource, 0, i, 0, &frame);
        buttons[i].SetDepth(0.5f);
    }
    ConfigureConsoleItem(&selectionButton, resource, 0, 4, 0, &frame);
    selectionButton.SetDepth(0.5f);
    clock.periodLabel.SetPosition(&firstClockPosition);
    clock.hourLabel.SetPosition(&secondClockPosition);
    clock.minuteLabel.SetPosition(&thirdClockPosition);
#else
    Frame frame(resource);
    background.Load(resource, 4, 0, 0, &frame);
    background.SetDepth(0.5f);
    foreground.Load(resource, 4, 1, 0, &frame);
    foreground.SetDepth(0.5f);
    for (s32 i = 0; i < 4; ++i) {
        frames[i].Load(resource, 0, i, 0, &frame);
        frames[i].SetDepth(0.5f);
    }
    selection.Load(resource, 0, 4, 0, &frame);
    selection.SetDepth(0.5f);
    Point first = firstClockPosition;
    clock.SetFirst(first);
    Point second = secondClockPosition;
    clock.SetSecond(second);
    Point third = thirdClockPosition;
    clock.SetThird(third);
#endif
    clock.SetDepth(0.4f);
    Refresh();
}
} // namespace SlotDisplay
