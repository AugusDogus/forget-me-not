#include "game/Directions.h"
#include "game/GameTime.h"
#include "game/FrameSelection.h"

extern Agc saveLoadGraphics;
#ifdef AWL_HOST
#include "game/Agc.inl"
#include "wlp1/CardConsole.h"
#include "wlp1/SaveSlot.h"
#else
extern AgcKeys<19> frameKeys_Wlp1_3748;
extern const u32 labelBlack;
extern const u32 labelWhite;
#endif
extern void* gMessageBank;

namespace SaveSlot {
#ifdef AWL_HOST
typedef CardConsole::Menu Menu;
typedef CardSlotWidget View;
typedef ConsoleItem Sprite;
typedef MenuTextLabel Label;
typedef TemporaryMenuText Buffer;
typedef MenuFormatter Formatter;
typedef AgcFrame Frame;
typedef Header Info;
#else
struct Point {
    f32 x, y;
};

struct Transform {
    u32 field00;
    virtual void SetPosition(const Point& position);
    virtual void ReservedC();
    virtual void SetDepth(f32 depth);
};

struct Sprite : Transform {
    u8 data[0x154 - 8];
};

struct Buffer {
    Buffer();
    virtual ~Buffer();
    u32 capacity;
    u8* data;
};

struct Label : Transform {
    u8 prefix[0x24 - 8];
    Buffer text;
    u8 data[0x98 - 0x30];
};

struct View {
    Sprite panel;
    Label player;
    Label chapter;
    Label farm;
    Label year;
    Label season;
    Label day;
    Label time;
};
#endif

struct Layout {
    u32 panel;
    u32 text;
};

extern "C" const Layout lbl_2_rodata_16EC[];

#ifndef AWL_HOST
struct Info {
    u8 header[8];
    u8 names[2][15];
    u32 ticks;
};

struct Menu {
    u8 data[0x3164];
    void* file;
};

struct Formatter {
    Formatter();

    virtual ~Formatter() {}

    const u8* text[8];
    u32 numbers[8];
    u32 values[8];
    u32 count;
};

#include "game/AgcElement.h"

extern "C" {
void SelectCardMenuFrame(Frame*, u32);
#else
extern "C" {
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
#endif
void SetMenuLabelText(Label*, const void*);
void SetMenuLabelColors(Label*, u32, u32);
const u8* GetMessageText(void*, u32, u32);
#ifndef AWL_HOST
s32 CopySaveSlotHeader(void*, Info*, s32);
bool IsSaveSlotOccupied(void*, s32);
void AssignTemporaryTextMessage(Buffer*, const u8*);
u8* GetTextBufferData(const Buffer*);
void ReserveTextBuffer(Buffer*, u32);
void ClearTextBuffer(Buffer*);
u32 MeasureFormattedMessageBytes(Formatter*, const u8*);
u8* FormatMessageIntoBuffer(Formatter*, u8*, const u8*);
#endif
}

inline void SetSprite(Sprite* sprite, const AgcKey& key) {
    ConfigureConsoleItem(sprite, &saveLoadGraphics, key.root, key.group, key.frame, NULL);
}

inline void Format(Label& label, Formatter& format, Buffer& source, Buffer& dest) {
    ReserveTextBuffer(&dest, MeasureFormattedMessageBytes(&format, GetTextBufferData(&source)));
    SetMenuLabelText(&label, FormatMessageIntoBuffer(&format, GetTextBufferData(&dest), GetTextBufferData(&source)));
}

inline void Place(Label& label, Point& point) {
#ifdef AWL_HOST
    label.SetPosition(&point);
#else
    label.SetPosition(point);
#endif
    label.SetDepth(200.0f);
}

extern "C" void PopulateCardSaveSlot(Menu* self, View* view, s32 slot) {
    Frame frame(&saveLoadGraphics);
    Point base, point;
    SetSprite(&view->panel, frameKeys_Wlp1_3748.entries[16 + slot]);
    SelectCardMenuFrame(&frame, lbl_2_rodata_16EC[slot].panel);
    base.x = frame.entry->x;
    base.y = frame.entry->y;
#ifdef AWL_HOST
    view->panel.SetPosition(&base);
#else
    view->panel.SetPosition(base);
#endif
    view->panel.SetDepth(300.0f);

    SelectCardMenuFrame(&frame, lbl_2_rodata_16EC[slot].text);
    f32 x = frame.entry->x;
    f32 y = frame.entry->y;
    base.x += x;
    base.y += 4.0f + y;

    Buffer source;
    Buffer dest;
    Formatter format;
    void* messages = gMessageBank;
    if (IsSaveSlotOccupied(self->file, slot)) {
        Info info;
        CopySaveSlotHeader(self->file, &info, slot);
        GameTime time;
        time.ticks = info.ticks;

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x6F));
        format.text[0] = info.names[0];
        Format(view->player, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        Place(view->player, point);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x71));
        format.text[0] = info.names[1];
        Format(view->farm, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.x += 260.0f;
        Place(view->farm, point);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x70));
        format.text[0] = GetMessageText(messages, 0x41, time.Chapter() + 4);
        Format(view->chapter, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.y += 24.0f;
        Place(view->chapter, point);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x72));
        format.numbers[0] = time.YearInChapter() + 1;
        Format(view->year, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.x += 332.0f;
        point.y += 24.0f;
        Place(view->year, point);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x73));
        format.text[0] = GetMessageText(messages, 0x41, time.Season());
        Format(view->season, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.y += 48.0f;
        Place(view->season, point);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x74));
        format.numbers[0] = time.Day() + 1;
        Format(view->day, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.x += 176.0f;
        point.y += 48.0f;
        Place(view->day, point);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x75));
        format.numbers[0] = time.Hour();
        format.numbers[1] = time.Minute() / 10;
        format.numbers[2] = time.Minute() % 10;
        Format(view->time, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.x += 330.0f;
        point.y += 48.0f;
        Place(view->time, point);

        SetMenuLabelColors(&view->player, labelWhite, labelBlack);
        SetMenuLabelColors(&view->chapter, labelWhite, labelBlack);
        SetMenuLabelColors(&view->farm, labelWhite, labelBlack);
        SetMenuLabelColors(&view->year, labelWhite, labelBlack);
        SetMenuLabelColors(&view->season, labelWhite, labelBlack);
        SetMenuLabelColors(&view->day, labelWhite, labelBlack);
        SetMenuLabelColors(&view->time, labelWhite, labelBlack);
    } else {
        ClearTextBuffer(&view->chapter.text);
        ClearTextBuffer(&view->farm.text);
        ClearTextBuffer(&view->year.text);
        ClearTextBuffer(&view->season.text);
        ClearTextBuffer(&view->day.text);
        ClearTextBuffer(&view->time.text);

        AssignTemporaryTextMessage(&source, GetMessageText(messages, 0x29, 0x76));
        format.numbers[0] = slot + 1;
        Format(view->player, format, source, dest);
        point.x = base.x;
        point.y = base.y;
        point.y += 24.0f;
        Place(view->player, point);
        SetMenuLabelColors(&view->player, labelWhite, labelBlack);
    }
}
} // namespace SaveSlot
