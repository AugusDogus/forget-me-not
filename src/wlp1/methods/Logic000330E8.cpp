#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "wlp1/StatusBook.h"

namespace StatusBook {
static void ShowFamilyMember(Row& row, s32 icon, s32 id, s32 detail) {
    row.present = 7;
    SetIcon(row, icon);
    row.name.SetText(GetDialogueSpeakerName(id));
    SetSprite(row.detail, detail);
}

extern "C" void BuildFamilyStatusRows(Menu* menu) {
    MenuFormatter formatter;
    TemporaryMenuText source(GetMessageText(gMessageBank, 0x41, 0x125));
    TemporaryMenuText text;
    menu->rows[0].present = 2;
    menu->rows[0].name.SetText(formatter.Format(text, source));
    ShowFamilyMember(menu->rows[1], 17, 0, 87);
    const u32 chapter = gClock->Chapter();
    if (chapter >= 1) {
        // Spouse IDs 2 through 4 select the matching parent and child portraits.
        const s32 spouse = gSaveGame->spouse;
        const s32 child = chapter == 1 ? 21 : chapter == 2 ? 24 : 27;
        ShowFamilyMember(menu->rows[2], 18 + spouse - 2, spouse, 88);
        ShowFamilyMember(menu->rows[3], child + spouse - 2, 1, 87);
    }
    ShowRows(menu, chapter >= 1 ? 4 : 2);
}
} // namespace StatusBook
#else
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Field.h"
#include "game/GameTime.h"

extern AgcKeys<89> frameKeys_Wlp1_34E8;
extern Agc assetsGraphics;
extern void* gMessageBank;

extern u8* gSaveGame;
extern GameTime* gClock;

namespace StatusLists {
struct Point {
    f32 x, y;
};

struct Transform {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);
};

struct Sprite : Transform {
    u8 data[0x154 - 8];
};

struct Label : Transform {
    u8 data[0x98 - 8];
};

struct Row {
    Sprite icon;
    Label name;
    Sprite detail;
    u32 present;
    s32 field344;
};

struct Menu {
    u8 data[0x58];
    void* audio;
    u8 data5C[0x1744 - 0x5C];
    Row rows[11];
    s32 field3B5C;
    s32 first;
    s32 count;
};

#include "game/AgcElement.h"

extern "C" {
void PositionVisibleStatusRows(Menu*, s32);
void SetConsoleItemFirstOverlay(Sprite*, s32);
void SetConsoleItemSecondOverlay(Sprite*, s32);
void SetMenuLabelText(Label*, const void*);
const void* GetDialogueSpeakerName(s32);
}

static inline void SetDetail(Menu* menu, s32 index, s32 icon) {
    const AgcKey& key = frameKeys_Wlp1_34E8.entries[icon];
    ConfigureConsoleItem(&menu->rows[index].detail, &assetsGraphics, key.root, key.group, key.frame, NULL);
}

static inline void ShowRows(Menu* menu, s32 count) {
    menu->count = count;
    menu->first = 0;
    PositionVisibleStatusRows(menu, menu->first);
}

static inline void SetName(Menu* menu, s32 index, s32 id) {
    SetMenuLabelText(&menu->rows[index].name, GetDialogueSpeakerName(id));
}

struct Buffer {
    Buffer();
    Buffer(const u8*);
    virtual ~Buffer();
    u32 capacity;
    u8* data;
};

struct Formatter {
    Formatter();

    virtual ~Formatter() {}

    const u8* strings[8];
    u32 numbers[8];
    u32 values[8];
    u32 count;
};

extern "C" {
const u8* GetMessageText(void*, u32, u32);
u8* GetTextBufferData(const Buffer*);
void ReserveTextBuffer(Buffer*, u32);
u32 MeasureFormattedMessageBytes(Formatter*, const u8*);
u8* FormatMessageIntoBuffer(Formatter*, u8*, const u8*);
}

enum SpouseId { Spouse2 = 2, Spouse3 = 3, Spouse4 = 4 };

static inline SpouseId Spouse() {
    return static_cast<SpouseId>(Field<s32>(gSaveGame, 0x27E54));
}

static inline s32 SpouseIcon(SpouseId spouse) {
    s32 icon;
    switch (spouse) {
    case Spouse2:
        icon = 18;
        break;
    case Spouse3:
        icon = 19;
        break;
    case Spouse4:
        icon = 20;
        break;
    }
    return icon;
}

static inline s32 ChildOffset(const SpouseId& spouse) {
    s32 offset;
    switch (spouse) {
    case Spouse2:
        offset = 0;
        break;
    case Spouse3:
        offset = 1;
        break;
    case Spouse4:
        offset = 2;
        break;
    }
    return offset;
}

static inline s32 ChildIcon(u32 chapter) {
    s32 icon;
    switch (static_cast<s32>(chapter)) {
    case 1:
        icon = 21;
        break;
    case 2:
        icon = 24;
        break;
    default:
        icon = 27;
        break;
    }
    return icon;
}

extern "C" void BuildFamilyStatusRows(Menu* menu) {
    for (s32 i = 0; i < 11; ++i) {
        menu->rows[i].present = 0;
    }
    u32 chapter = gClock->Chapter();
    const u8* const& message = GetMessageText(gMessageBank, 0x41, 0x125);
    Buffer source(message);
    Buffer text;
    Formatter formatter;
    u8* const& input = GetTextBufferData(&source);
    const u32& length = MeasureFormattedMessageBytes(&formatter, input);
    ReserveTextBuffer(&text, length);
    u8* const& src = GetTextBufferData(&source);
    u8* const& dst = GetTextBufferData(&text);
    FormatMessageIntoBuffer(&formatter, dst, src);
    menu->rows[0].present = 2;
    SetMenuLabelText(&menu->rows[0].name, GetTextBufferData(&text));
    menu->rows[1].present = 7;
    {
        Frame frame(&assetsGraphics);
        ConfigureConsoleItem(&menu->rows[1].icon, &assetsGraphics, frameKeys_Wlp1_34E8.entries[17].root,
                    frameKeys_Wlp1_34E8.entries[17].group, frameKeys_Wlp1_34E8.entries[17].frame,
                    NULL);
        SetConsoleItemFirstOverlay(&menu->rows[1].icon, 0);
        SetConsoleItemSecondOverlay(&menu->rows[1].icon, 1);
    }
    SetName(menu, 1, 0);
    SetDetail(menu, 1, 87);
    s32 count = 2;
    if (chapter >= 1) {
        // InitializeSecondChapterSave sets the spouse ID to 2, 3, or 4 before this chapter.
        SpouseId spouse = Spouse();
        s32 icon;
        menu->rows[2].present = 7;
        icon = SpouseIcon(spouse);
        {
            Frame frame(&assetsGraphics);
            ConfigureConsoleItem(&menu->rows[2].icon, &assetsGraphics, frameKeys_Wlp1_34E8.entries[icon].root,
                        frameKeys_Wlp1_34E8.entries[icon].group,
                        frameKeys_Wlp1_34E8.entries[icon].frame, NULL);
            SetConsoleItemFirstOverlay(&menu->rows[2].icon, 0);
            SetConsoleItemSecondOverlay(&menu->rows[2].icon, 1);
        }
        SetName(menu, 2, spouse);
        SetDetail(menu, 2, 88);
        s32 offset;
        menu->rows[3].present = 7;
        offset = ChildOffset(spouse);
        icon = ChildIcon(chapter);
        {
            Frame frame(&assetsGraphics);
            ConfigureConsoleItem(&menu->rows[3].icon, &assetsGraphics,
                        frameKeys_Wlp1_34E8.entries[icon + offset].root,
                        frameKeys_Wlp1_34E8.entries[icon + offset].group,
                        frameKeys_Wlp1_34E8.entries[icon + offset].frame, NULL);
            SetConsoleItemFirstOverlay(&menu->rows[3].icon, 0);
            SetConsoleItemSecondOverlay(&menu->rows[3].icon, 1);
        }
        SetName(menu, 3, 1);
        SetDetail(menu, 3, 87);
        count = 4;
    }
    ShowRows(menu, count);
}

} // namespace StatusLists
#endif
