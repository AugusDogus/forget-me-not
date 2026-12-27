#include "game/Memory.h"
#include "game/Task.h"

struct TimerBounds {
    f32 x, y, width, height;
};

extern "C" {
void OSInitStopwatch(void*, const char*);
void* memset(void*, int, size_t);
extern const TimerBounds lbl_1_rodata_0[];
extern const u32 labelBlack;
}

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"

extern "C" AgcWindow* ConstructAgcWindow(AgcWindow*, u32, u32, WindowState, u32, u8,
                                         f32, f32, f32, f32, f32);

TimerDisplay::TimerDisplay(s32 format, const f32& x, const f32& y, f32 depth)
    : mode(format), minutes(0), seconds(0), tenths(0), color(labelBlack) {
    const TimerBounds& bounds = lbl_1_rodata_0[format];
    ConstructAgcWindow(&frame, 0xFFFF00FF, 0, Closed, 0, 0, x, y, bounds.width, bounds.height, depth);
    memset(digits, 0, sizeof(digits));
}
#else
struct DisplayBox {
    DisplayBox(f32 x, f32 y, f32 width, f32 height, f32 scale, u32 color, u32 background, s32 style,
               s32 texture, bool flag);
    virtual ~DisplayBox();
    u8 data[0x34];
};

struct TimerDisplay : DisplayBox {
    TimerDisplay(s32 format, const f32& x, const f32& y, f32 scale)
        : DisplayBox(x, y, lbl_1_rodata_0[format].width, lbl_1_rodata_0[format].height, scale,
                     0xFFFF00FF, 0, 3, 0, false) {
        mode = format;
        memset(digits, 1, sizeof(digits));
        color = labelBlack;
    }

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
TimerTask::TimerTask(u32 duration, s32 format) {
    state = 0;
    seconds = 0;
    tenths = 0;
    limit = duration;
    limitTenths = limit * 10;
    millis = 0.0f;
#ifdef AWL_HOST
    visible = false;
#else
    flag = false;
#endif
    countUp = true;
    mode = format;
    OSInitStopwatch(stopwatch, "tokei");
    display = new ("minicommon.cpp", 333)
        TimerDisplay(mode, lbl_1_rodata_0[mode].x, lbl_1_rodata_0[mode].y, 2.0f);
}
