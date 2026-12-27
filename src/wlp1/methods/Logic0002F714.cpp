#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Virtual.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "wlp1/Calendar.h"

extern AgcKeys<19> frameKeys_Wlp1_3280;
extern "C" {
extern Agc calendarGraphics;
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
}

static const AgcFrameData& CalendarFrame(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_3280.entries[index];
    return *calendarGraphics.Frame(key.root, key.group, key.frame);
}

static void SetCalendarImage(ConsoleItem& image, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_3280.entries[index];
    ConfigureConsoleItem(&image, &calendarGraphics, key.root, key.group, key.frame, NULL);
}

Point CalendarScreen::Position(u32 dayIndex, u32 offsetKey) const {
    const AgcFrameData& offset = CalendarFrame(offsetKey);
    Point position = {anchors[dayIndex].x + offset.x, anchors[dayIndex].y + offset.y};
    return position;
}

void CalendarScreen::PlaceEvent(ConsoleItem& icon, u32 key, u32 dayIndex, u32 ordinal) {
    Point position = Position(dayIndex, 16 + ordinal);
    SetCalendarImage(icon, key);
    icon.SetPosition(&position);
    icon.SetDepth(900.0f);
}

extern "C" void InitializeCalendarLayout(CalendarScreen* self) {
    GameClock* clock = gClock;
    SetCalendarImage(self->background, 0);
    Point corner = {-320.0f, -240.0f};
    self->background.SetPosition(&corner);
    self->background.SetDepth(1000.0f);
    for (u32 i = 0; i < 10; ++i) {
        const AgcFrameData& frame = CalendarFrame(i + 5);
        MenuPoint position = {frame.x, frame.y};
        self->anchors[i].SetPosition(position);
        self->anchors[i].SetDepth(900.0f);
    }
    SetCalendarImage(self->today, 1);
    Point today = self->Position(clock->Day(), 15);
    self->today.SetPosition(&today);
    self->today.SetDepth(800.0f);
    self->cursor.enabled = false;
    self->cursor.SetDepth(660.0f);
    PopulateCalendarEvents(self, clock->Chapter(), clock->YearInChapter(), clock->Season());
    PositionCalendarCursor(self);
}

extern "C" void PositionCalendarCursor(CalendarScreen* self) {
    Point position = self->Position(self->day, 15);
    self->cursor.SetPosition(&position);
}
#else
struct CalendarPoint {
    f32 x, y;
};

struct CalendarElement : VirtualSlots<4, 8> {
    virtual void SetPosition(const CalendarPoint& position);
    virtual void GetPosition(CalendarPoint& position) const;
    virtual void SetDepth(f32 depth);
};

extern "C" {
extern u32 consoleAgcNodeVtable[];
extern u32 consoleStorageElementVtable[];
extern u32 agcFrameVtable[];
extern const Vec unitScaleVector;
}

void SelectFrame_Wlp1_30CB0(AgcFrameSlot*, u32);

// The frame uses module-specific base tables during construction and teardown.
struct CalendarFrame {
    u32* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    CalendarFrame(Agc* agc, const Vec& start)
        : table(consoleAgcNodeVtable), resource(agc), position(start), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = agcFrameVtable;
    }

    void Destroy() {
        table = agcFrameVtable;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Select(u32 index) {
        SelectFrame_Wlp1_30CB0(reinterpret_cast<AgcFrameSlot*>(this), index);
    }

    void Position(u32 index, CalendarPoint& position) {
        Select(index);
        position.x = frame->x;
        position.y = frame->y;
    }
};

struct CalendarAnchor : CalendarElement {
    u8 data[0xC];
};

struct CalendarImage : CalendarElement {
    u8 data[0x14C];
};

struct CalendarCursor : CalendarElement {
    u8 data[0x255 - 8];
    u8 visible;
    u8 state[0x274 - 0x256];
};

struct CalendarLayout {
    u8 prefix[0x50];
    CalendarImage background;
    CalendarCursor cursor;
    CalendarAnchor anchors[10];
    CalendarImage today;
    u8 data[0x2EB0 - 0x634];
    s32 day;
};

extern AgcKeys<19> frameKeys_Wlp1_3280;

extern "C" {
extern Agc calendarGraphics;
void PopulateCalendarEvents(CalendarLayout*, u32, u32, u32);
void PositionCalendarCursor(CalendarLayout*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
}

static inline void SetCalendarImage(CalendarImage& image, u32 key) {
    ConfigureConsoleItem(&image, &calendarGraphics, frameKeys_Wlp1_3280.entries[key].root,
                frameKeys_Wlp1_3280.entries[key].group, frameKeys_Wlp1_3280.entries[key].frame,
                NULL);
}

extern "C" void InitializeCalendarLayout(CalendarLayout* self) {
    CalendarFrame frame(&calendarGraphics, origin);
    CalendarPoint pos;
    GameClock* clock = gClock;
    SetCalendarImage(self->background, 0);
    CalendarPoint corner = {-320.0f, -240.0f};
    self->background.SetPosition(corner);
    self->background.SetDepth(1000.0f);
    for (u32 i = 0; i < 10; i++) {
        frame.Position(i + 5, pos);
        self->anchors[i].SetPosition(pos);
        self->anchors[i].SetDepth(900.0f);
    }
    SetCalendarImage(self->today, 1);
    frame.Select(15);
    f32 x = frame.frame->x;
    f32 y = frame.frame->y;
    self->anchors[clock->Day()].GetPosition(pos);
    pos.x += x;
    pos.y += y;
    self->today.SetPosition(pos);
    self->today.SetDepth(800.0f);
    self->cursor.visible = 0;
    self->cursor.SetDepth(660.0f);
    PopulateCalendarEvents(self, clock->Chapter(), clock->YearInChapter(), clock->Season());
    PositionCalendarCursor(self);
    frame.Destroy();
}

extern "C" void PositionCalendarCursor(CalendarLayout* self) {
    CalendarFrame frame(&calendarGraphics, origin);
    CalendarPoint pos;
    frame.Select(15);
    f32 x = frame.frame->x;
    f32 y = frame.frame->y;
    self->anchors[self->day].GetPosition(pos);
    pos.x += x;
    pos.y += y;
    self->cursor.SetPosition(pos);
    frame.Destroy();
}
#endif
