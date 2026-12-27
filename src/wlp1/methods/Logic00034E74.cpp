#ifdef AWL_HOST
#include "wlp1/StatusBook.h"

namespace StatusBook {
extern "C" {
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
s32 ShowClippedLabel(ClippedLabel*);
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
void ApplyMenuCaptionName(NamedLabel*);

void PositionVisibleStatusRows(Menu* menu, s32 first) {
    for (s32 i = 0; i < 4 && first + i < menu->count; ++i) {
        Row& row = menu->rows[first + i];
        const Point point = Position(8 + i);
        const Point name = {point.x + 60.0f, point.y - 12.0f};
        const Point detail = {point.x + 288.0f, point.y};
        row.icon.SetPosition(&point);
        row.name.SetPosition(&name);
        row.detail.SetPosition(&detail);
        row.icon.SetDepth(900.0f);
        row.name.SetDepth(900.0f);
        row.detail.SetDepth(900.0f);
    }
}

void SelectAssetsMenuTab(Menu* menu, s32 tab) {
    SetSprite(menu->tabs[menu->tab], 75 + menu->tab);
    Place(menu->tabs[menu->tab], 1 + menu->tab);
    menu->tab = tab;
    SetSprite(menu->tabs[tab], 70 + tab);
    Place(menu->tabs[tab], 1 + tab);
    switch (tab) {
    case 0: BuildFamilyStatusRows(menu); break;
    case 1: BuildBuildingStatusRows(menu); break;
    case 2: BuildBarnStatusRows(menu); break;
    case 3: BuildCoopStatusRows(menu); break;
    case 4: BuildPetStatusRows(menu); break;
    }
    Point point = menu->tabs[tab].position;
    point.y -= 16.0f;
    NamedLabel& tooltip = menu->tooltip;
    tooltip.SetPosition(&point);
    TemporaryMenuText text(GetMessageText(gMessageBank, 0x41, 0x14D + tab));
    SetMenuCaptionName(&tooltip, &text);
    ApplyMenuCaptionName(&tooltip);
    tooltip.enabled = true;
    ShowClippedLabel(&tooltip);
    SetConsoleItemMovement(&tooltip, false, 0.3f);
}
}

void Menu::ChangeTab(s32 delta) {
    SelectAssetsMenuTab(this, (tab + delta + 5) % 5);
}
} // namespace StatusBook
#else
#include "game/Directions.h"
#include "game/FrameSelection.h"

extern AgcKeys<89> frameKeys_Wlp1_34E8;
extern Agc assetsGraphics;
extern void* gMessageBank;

namespace StatusPages {
enum Tab { First, Second, Third, Fourth, Fifth };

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

struct Tooltip : Transform {
    u8 data[0x255 - 8];
    bool visible;
};

struct Row {
    Sprite icon;
    Label name;
    Label text;
    u8 data[0x340 - 0x284];
    u32 present;
    s32 field344;
};

struct Menu {
    u8 data[0x1B0];
    Tooltip tooltip;
    u8 data408[0x9FC - 0x408];
    Sprite tabs[5];
    u8 data10A0[0x1744 - 0x10A0];
    Row rows[11];
    u8 data3B5C[0xC];
    Tab tab;
};

struct Buffer {
    Buffer();
    virtual ~Buffer();
    u32 capacity;
    u8* data;
};

#include "game/AgcElement.h"

extern "C" {
void SelectAssetsMenuFrame(Frame*, u32);
void BuildFamilyStatusRows(Menu*);
void BuildBuildingStatusRows(Menu*);
void BuildBarnStatusRows(Menu*);
void BuildCoopStatusRows(Menu*);
void BuildPetStatusRows(Menu*);
void SetupAssetsMenuTooltip(Menu*, Tab);
void SetConsoleItemMovement(Tooltip*, u8, f32);
void ShowClippedLabel(Tooltip*);
void SetMenuCaptionName(Tooltip*, Buffer*);
void ApplyMenuCaptionName(Tooltip*);
const void* GetMessageText(void*, s32, s32);
void AssignTemporaryTextMessage(Buffer*, const void*);
}

inline void PlaceName(Label& label, const Point& point) {
    Point name = {0.0f, 0.0f};
    name.x = 60.0f + point.x;
    name.y = -12.0f + point.y;
    label.SetPosition(name);
}

extern "C" void PositionVisibleStatusRows(Menu* menu, s32 first) {
    Frame frame(&assetsGraphics);
    Point point;
    for (s32 i = 0; i < 4; ++i) {
        s32 index = first + i;
        if (index < 11 && menu->rows[index].present) {
            SelectAssetsMenuFrame(&frame, i + 8);
            point.x = frame.entry->x;
            point.y = frame.entry->y;
            menu->rows[index].icon.SetPosition(point);

            PlaceName(menu->rows[index].name, point);

            Point text = {0.0f, 0.0f};
            text.x = 288.0f + point.x;
            text.y = point.y;
            menu->rows[index].text.SetPosition(text);

            menu->rows[index].icon.SetDepth(900.0f);
            menu->rows[index].name.SetDepth(900.0f);
            menu->rows[index].text.SetDepth(900.0f);
        }
    }
}

inline void SetTab(Menu* menu, Frame& frame, Point& point, s32 index, const AgcKey* entries) {
    ConfigureConsoleItem(&menu->tabs[index], &assetsGraphics, entries[index].root, entries[index].group,
                entries[index].frame, NULL);
    SelectAssetsMenuFrame(&frame, index + 1);
    point.x = frame.entry->x;
    point.y = frame.entry->y;
    menu->tabs[index].SetPosition(point);
    menu->tabs[index].SetDepth(900.0f);
}

extern "C" void SelectAssetsMenuTab(Menu* menu, Tab tab) {
    Frame frame(&assetsGraphics);
    Point point;
    s32 index = menu->tab;
    SetTab(menu, frame, point, index, frameKeys_Wlp1_34E8.entries + 75);
    menu->tab = tab;
    index = menu->tab;
    SetTab(menu, frame, point, index, frameKeys_Wlp1_34E8.entries + 70);
    switch (menu->tab) {
    case First:
        BuildFamilyStatusRows(menu);
        break;
    case Second:
        BuildBuildingStatusRows(menu);
        break;
    case Third:
        BuildBarnStatusRows(menu);
        break;
    case Fourth:
        BuildCoopStatusRows(menu);
        break;
    case Fifth:
        BuildPetStatusRows(menu);
        break;
    }
    SetupAssetsMenuTooltip(menu, tab);
}

extern "C" void SetupAssetsMenuTooltip(Menu* menu, Tab tab) {
    Point point;
    menu->tabs[tab].GetPosition(point);
    point.y += -16.0f;
    menu->tooltip.SetPosition(point);

    Buffer text;
    void* messages = gMessageBank;
    s32 message;
    switch (tab) {
    case First:
        message = 0x14D;
        break;
    case Second:
        message = 0x14E;
        break;
    case Third:
        message = 0x14F;
        break;
    case Fourth:
        message = 0x150;
        break;
    case Fifth:
        message = 0x151;
        break;
    }
    AssignTemporaryTextMessage(&text, GetMessageText(messages, 0x41, message));
    SetMenuCaptionName(&menu->tooltip, &text);
    ApplyMenuCaptionName(&menu->tooltip);
    menu->tooltip.visible = true;
    ShowClippedLabel(&menu->tooltip);
    SetConsoleItemMovement(&menu->tooltip, 0, 0.3f);
}
} // namespace StatusPages
#endif
