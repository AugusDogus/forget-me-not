#include "game/State.h"
#include "game/Task.h"
#include "game/Field.h"

// Dolphin stores the bus clock frequency in low memory.
#ifdef AWL_HOST
static const volatile u32* const busClock = &__OSBusClock;
#else
static const volatile u32* const busClock = reinterpret_cast<const volatile u32*>(0x800000F8);
#endif

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"
#include "wlp0/BoardDisplay.h"
#else
struct DisplayBox {
    virtual ~DisplayBox();
    u8 data[0x34];
};

struct TimerDisplay : DisplayBox {
    ~TimerDisplay();
    s32 mode;
    u32 minutes, seconds, tenths;
    u16 digits[7];
    u32 color;
};

struct TimerTask : Task {
    TimerTask(u32 duration, s32 format);
    ~TimerTask();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    s32 state;
    bool flag;
    bool countUp;
    s32 mode;
    u32 limit;
    u32 limitTenths;
    u32 seconds;
    u32 tenths;
    f32 millis;
    u8 padding[4];
    u8 stopwatch[0x30];
    u8 reserved[0x20];
    TimerDisplay* display;
    u8 tail[4];
};
#endif
TimerTask::~TimerTask() {
    delete display;
}

extern "C" {
extern const u16 minigameTimerDigitCodes[];
extern const u32 labelRed;

static inline void ShowTime(TimerDisplay* display, u32 tenths, bool roundUp) {
    switch (display->mode) {
    case 1:
        display->seconds = (roundUp ? tenths + 9 : tenths) / 10;
        display->digits[0] = minigameTimerDigitCodes[display->seconds / 10 % 10];
        display->digits[1] = minigameTimerDigitCodes[display->seconds % 10];
        display->digits[2] = 0;
        break;
    case 0:
        display->tenths = tenths % 10;
        display->seconds = tenths / 10 % 60;
        display->minutes = tenths / 600;
        display->digits[0] = minigameTimerDigitCodes[display->minutes % 10];
        display->digits[1] = 0x80CF;
        display->digits[2] = minigameTimerDigitCodes[display->seconds / 10 % 10];
        display->digits[3] = minigameTimerDigitCodes[display->seconds % 10];
        display->digits[4] = 0x80CF;
        display->digits[5] = minigameTimerDigitCodes[tenths % 10];
        display->digits[6] = 0;
        break;
    }
}

static inline void RefreshTime(TimerTask* self) {
    if (self->countUp) {
        ShowTime(self->display, self->tenths, false);
    } else {
        ShowTime(self->display, self->limitTenths - self->tenths, true);
    }
}

void SetMinigameTimeLimit(TimerTask* self, u32 duration) {
    self->limit = duration;
    self->limitTenths = self->limit * 10;
    RefreshTime(self);
}

void OSResetStopwatch(void*);
void OSStartStopwatch(void*);
void OSStopStopwatch(void*);
s64 OSCheckStopwatch(void*);

static inline void ReadTimer(TimerTask* self) {
    OSStopStopwatch(self->stopwatch);
    f32 ticks = OSCheckStopwatch(self->stopwatch);
    ticks /= (*busClock / 4) / 1000;
    self->millis += ticks;
    OSResetStopwatch(self->stopwatch);
}

static inline void AdvanceTimer(TimerTask* self) {
    self->millis -= 100.0f;
    ++self->tenths;
    self->seconds = self->tenths / 10;
    RefreshTime(self);
}

static inline void UpdateColor(TimerTask* self) {
    if (self->limitTenths - self->tenths < 100) {
        self->display->color = labelRed;
    }
}

void PauseMinigameTimer(TimerTask* self) {
    ReadTimer(self);
    if (self->millis >= 100.0f) {
        AdvanceTimer(self);
    }
    UpdateColor(self);
}

#ifndef AWL_HOST
extern StateEntry<TimerTask, 2> miniCommonTable0[];
#endif

s32 UpdateMinigameTimer(TimerTask* self, StateEvent*) {
    ReadTimer(self);
    OSStartStopwatch(self->stopwatch);
    if (self->millis >= 100.0f) {
        AdvanceTimer(self);
        UpdateColor(self);
        if (self->seconds >= self->limit) {
            self->state = 3;
            (self->*miniCommonTable0[self->state].enter)();
        }
    }
    return 0;
}
}

#ifdef AWL_HOST
extern "C" {
void DrawAgcWindowIfVisible(AgcWindow*);
s32 DrawOutlinedText(MessageLayout*, const u8*, u32, u32, u32);
extern const f32 lbl_1_rodata_20[], lbl_1_rodata_28[];
extern const u32 labelTransparent, labelBlack;
s32 BeginMinigameTimerUpdate(MiniCommon*, StateEvent*);

void ResetMinigameTimer(TimerTask* self) {
    OSStopStopwatch(self->stopwatch);
    OSResetStopwatch(self->stopwatch);
    self->millis = 0.0f;
    self->seconds = self->tenths = 0;
    self->display->color = labelBlack;
}

void StartMinigameTimer(TimerTask* self) {
    OSResetStopwatch(self->stopwatch);
    OSStartStopwatch(self->stopwatch);
}

void FinishMinigameTimer(TimerTask* self) { self->display->color = labelBlack; }
}

s32 TimerTask::BeginUpdate(u32) { return BeginMinigameTimerUpdate(this, NULL); }

s32 TimerTask::Draw(u32) {
    DrawAgcWindowIfVisible(&display->frame);
    MessageLayout text(3, display->color, labelTransparent, lbl_1_rodata_20[mode],
                       lbl_1_rodata_28[mode], 1.0f, 0.0f);
    // The message renderer consumes the original two-byte glyph codes in disc order.
    u8 digits[14];
    for (u32 i = 0; i < 7; ++i) {
        digits[2 * i] = display->digits[i] >> 8;
        digits[2 * i + 1] = display->digits[i] & 0xFF;
    }
    DrawOutlinedText(&text, digits, 0, 0, 0);
    return 0;
}
#else
struct TextBase {
    virtual ~TextBase() {}
};

struct TimerText : TextBase {
    TimerText(s32 font, f32 x, f32 y, f32 scale, f32 rotation, u32 color, u32 background);

    virtual ~TimerText() {}

    u8 data[0x48];
};

extern "C" {
void DrawAgcWindowIfVisible(void*);
void DrawOutlinedText(TimerText*, const u16*, s32, s32, s32);
extern const f32 lbl_1_rodata_20[];
extern const f32 lbl_1_rodata_28[];
extern const u32 labelTransparent;

s32 DrawMinigameTimer(void* self) {
    void* display = Field<void*>(self, 0xC0);
    DrawAgcWindowIfVisible(display);
    s32 mode = Field<s32>(display, 0x38);
    TimerText text(3, lbl_1_rodata_20[mode], lbl_1_rodata_28[mode], 1.0f, 0.0f,
                   Field<u32>(display, 0x58), labelTransparent);
    DrawOutlinedText(&text, &Field<u16>(display, 0x48), 0, 0, 0);
    return 0;
}
}
#endif
