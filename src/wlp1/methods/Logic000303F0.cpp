#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Virtual.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "wlp1/Calendar.h"
typedef CalendarScreen CalendarLayout;
typedef TemporaryMenuText CalendarText;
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
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
}

static inline void SetCalendarImage(CalendarImage& image, u32 key) {
    ConfigureConsoleItem(&image, &calendarGraphics, frameKeys_Wlp1_3280.entries[key].root,
                frameKeys_Wlp1_3280.entries[key].group, frameKeys_Wlp1_3280.entries[key].frame,
                NULL);
}

struct CalendarFormatter {
    u32* table;
    const void* strings[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 flags;
};

struct CalendarText {
    u32* table;
    u32 capacity;
    u8* buffer;
};

extern "C" {
extern u32 consoleMessageFormatterVtable[];
void* ConstructMessageFormatter(void*);
u32 MeasureFormattedMessageBytes(void*, const u8*);
u8* FormatMessageIntoBuffer(void*, u8*, const u8*);
u8* GetTextBufferData(const CalendarText*);
void ReserveTextBuffer(void*, u32);
void ConstructTemporaryTextBuffer(void*);
void DestroyTemporaryTextBuffer(void*, s16);
}

static inline void DestroyFormatter(CalendarFormatter* formatter) {
    if (formatter) {
        formatter->table = consoleMessageFormatterVtable;
    }
}

struct CalendarDay {
    CalendarText text;
    CalendarImage marker;
    CalendarImage holiday;
    CalendarImage market;
    u32 flags;
};
#endif

struct CalendarEvent {
    enum Kind { Market = 4, Holiday = 8 };

    u32 chapter;
    u32 year;
    u32 season;
    u32 day;
    u32 message;
    Kind kind;
    u32 mask;

    bool Matches(u32 c, u32 y, u32 s, u32 d) const {
        if ((mask & 8) && d != day) {
            return false;
        }
        if ((mask & 4) && s != season) {
            return false;
        }
        if ((mask & 2) && y != year) {
            return false;
        }
        if ((mask & 1) && c != chapter) {
            return false;
        }
        if ((mask & 16) && c == 0) {
            return false;
        }
        return true;
    }
};

extern "C" {
// All four rows use Market or Holiday, the two label kinds handled below.
extern const CalendarEvent lbl_2_rodata_14BC[4];
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
#ifndef AWL_HOST
void ClearTextBuffer(CalendarText*);
void AssignTextBufferMessage(CalendarText*, const u8*);
void AssignTemporaryTextMessage(CalendarText*, const u8*);
#endif
}

extern "C" bool BuildCalendarDayEvents(CalendarLayout* self, CalendarDay* day, u32 chapter, u32 year,
                           u32 season, u32 dayIndex) {
    CalendarText marker, market, holiday;
#ifndef AWL_HOST
    ConstructTemporaryTextBuffer(&marker);
    ConstructTemporaryTextBuffer(&market);
    ConstructTemporaryTextBuffer(&holiday);
#endif
    void* messages = gMessageBank;
    const CalendarEvent* event;
    CalendarText* label;
    for (s32 i = 0; i < 4; ++i) {
        event = &lbl_2_rodata_14BC[i];
        if (event->Matches(chapter, year, season, dayIndex)) {
            const CalendarEvent::Kind& kind = event->kind;
            switch (kind) {
            case CalendarEvent::Market:
                label = &market;
                break;
            case CalendarEvent::Holiday:
                label = &holiday;
                break;
            }
            ClearTextBuffer(label);
            AssignTextBufferMessage(label, GetMessageText(messages, 0x41, event->message));
            day->flags |= kind;
        }
    }

#ifdef AWL_HOST
    MenuFormatter formatter;
    s32 count = 0;
    if (day->flags & 1) {
        self->PlaceEvent(day->marker, 2, dayIndex, count);
        formatter.text[count++] = GetTextBufferData(&marker);
    }
    if (day->flags & CalendarEvent::Market) {
        self->PlaceEvent(day->market, 3, dayIndex, count);
        formatter.text[count++] = GetTextBufferData(&market);
    }
    if (day->flags & CalendarEvent::Holiday) {
        self->PlaceEvent(day->holiday, 4, dayIndex, count);
        formatter.text[count++] = GetTextBufferData(&holiday);
    }
    ClearTextBuffer(&day->text);
    if (count) {
        // The original loop fills only the first unused line.
        if (count < 3) {
            formatter.text[count] = GetMessageText(messages, 0x41, 0x128);
        }
        CalendarText format(GetMessageText(messages, 0x29, 0xC5));
        formatter.Format(day->text, format);
    } else {
        AssignTemporaryTextMessage(&day->text, GetMessageText(messages, 0x29, 0xC4));
    }
#else
    CalendarFrame frame(&calendarGraphics, origin);
    CalendarFormatter formatter;
    ConstructMessageFormatter(&formatter);
    CalendarPoint offsets[3];
    frame.Position(16, offsets[0]);
    frame.Position(17, offsets[1]);
    frame.Position(18, offsets[2]);

    s32 count = 0;
    CalendarPoint pos;
    if (day->flags & 1) {
        self->anchors[dayIndex].GetPosition(pos);
        pos.x += offsets[count].x;
        pos.y += offsets[count].y;
        SetCalendarImage(day->marker, 2);
        day->marker.SetPosition(pos);
        day->marker.SetDepth(900.0f);
        formatter.strings[count] = GetTextBufferData(&marker);
        ++count;
    }
    if (day->flags & CalendarEvent::Market) {
        self->anchors[dayIndex].GetPosition(pos);
        pos.x += offsets[count].x;
        pos.y += offsets[count].y;
        SetCalendarImage(day->market, 3);
        day->market.SetPosition(pos);
        day->market.SetDepth(900.0f);
        formatter.strings[count] = GetTextBufferData(&market);
        ++count;
    }
    if (day->flags & CalendarEvent::Holiday) {
        self->anchors[dayIndex].GetPosition(pos);
        pos.x += offsets[count].x;
        pos.y += offsets[count].y;
        SetCalendarImage(day->holiday, 4);
        day->holiday.SetPosition(pos);
        day->holiday.SetDepth(900.0f);
        formatter.strings[count] = GetTextBufferData(&holiday);
        ++count;
    }

    CalendarText format;
    ConstructTemporaryTextBuffer(&format);
    if (count > 0) {
        for (s32 i = count; i < 3; ++i) {
            formatter.strings[count] = GetMessageText(messages, 0x41, 0x128);
        }
        AssignTemporaryTextMessage(&format, GetMessageText(messages, 0x29, 0xC5));
        ClearTextBuffer(&day->text);
        ReserveTextBuffer(&day->text, MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&day->text), GetTextBufferData(&format));
    } else {
        ClearTextBuffer(&day->text);
        AssignTemporaryTextMessage(&day->text, GetMessageText(messages, 0x29, 0xC4));
    }
    DestroyTemporaryTextBuffer(&format, -1);
    DestroyFormatter(&formatter);
    frame.Destroy();
    DestroyTemporaryTextBuffer(&holiday, -1);
    DestroyTemporaryTextBuffer(&market, -1);
    DestroyTemporaryTextBuffer(&marker, -1);
#endif
    return true;
}
