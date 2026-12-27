#include "game/FrameEvents.h"
#include "game/ConsoleMenu.h"
#include "game/MenuAnchor.h"
#include "game/Agc.h"
#include "game/FileManager.h"
#include "game/Gpl.h"
#ifdef AWL_HOST
#include "wlp1/Calendar.h"
#endif

extern "C" {
void ResetMenuAudio();
#ifndef AWL_HOST
void InitializeCalendarLayout(void*);
#endif
void InitializeDiaryPage(void*);
void SetRecordsScreenPhase(void*, s32);
}

#ifndef AWL_HOST
struct CalendarCell {
    CalendarCell();
    ~CalendarCell();
    u8 data[0x40C];
};

struct CalendarScreen : Task, virtual MenuDialog {
    CalendarScreen();
    virtual ~CalendarScreen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    IconPicture background;
    MenuLabelBase label;
    MenuAnchor positions[10];
    IconPicture heading;
    CalendarCell days[10];
    s32 mode;
    s32 day;
    u8 closed;
    s32 destination;
    s32 page;
    s32 action;
    s32 arguments[3];
};
#endif

CalendarScreen::CalendarScreen()
#ifdef AWL_HOST
    : background(NULL), today(NULL), phase(0), day(gClock->Day()), closed(false), result() {
    result.current = result.next = 32;
#else
    : mode(0), day(gClock->Day()), closed(0), destination(32), page(32), action(0) {
    arguments[0] = arguments[1] = arguments[2] = 0;
#endif
    ResetMenuAudio();
    InitializeCalendarLayout(this);
}

CalendarScreen::~CalendarScreen() {}

#ifndef AWL_HOST
struct MenuSelection {
    s32 data[3];
};

extern "C" MenuSelection lbl_2_rodata_1588;

struct RecordsScreen : Task {
    RecordsScreen();
    virtual ~RecordsScreen();
    virtual s32 BeginUpdate(u32);
    virtual void Close();

    IconPicture background;
    u8 data[0x70];
    s32 mode;
    s32 index;
    s32 count;
    MenuSelection selection;
    s32 destination;
    s32 page;
    s32 action;
    s32 arguments[3];
    u8 closed;
    s32 state;
};

RecordsScreen::RecordsScreen()
    : mode(0), index(0), count(0), selection(lbl_2_rodata_1588), destination(32), page(32),
      action(0) {
    arguments[0] = arguments[1] = arguments[2] = 0;
    closed = 0;
    state = 0;
    InitializeDiaryPage(this);
    SetRecordsScreenPhase(this, 0);
}
#endif

struct CalendarFiles {
    struct Pair {
        const char* graphics;
        const char* textures;
    } season[4];
};

extern "C" {
extern AgcHeader* calendarHeader;
extern TexturePalette* calendarTextures;
extern Agc calendarGraphics;
extern const CalendarFiles lbl_2_rodata_152C;
void OnMenuGraphicsLoaded();

void LoadCalendarGraphics(u32 season) {
    if (!calendarHeader) {
        CalendarFiles paths = lbl_2_rodata_152C;
        calendarHeader = static_cast<AgcHeader*>(gFiles->Load(paths.season[season].graphics));
        LoadTexturePalette(&calendarTextures, paths.season[season].textures);
        calendarGraphics.Set(calendarHeader, calendarTextures);
        OnMenuGraphicsLoaded();
    }
}
}
