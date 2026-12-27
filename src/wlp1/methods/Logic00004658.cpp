#ifdef AWL_HOST
#include "game/FrameSelection.h"
#include "game/Agc.inl"
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "wlp1/SeedMakerMenus.h"

extern AgcKeys<34> frameKeys_Wlp1_0478;
extern "C" {
extern Agc seedInputGraphics;
extern const u32 labelWhite, labelBlack;
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void PositionMenuPageLabels(PairLabel*, const Point*, const Point*);
void SetMoneyCounterColors(MoneyCounter*, u32, u32);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);
void SetClockLabelTime(ClockLabel*, const GameTime*);
void PlayPreviewCharacterMotion(ModelPreview*, s32, f32);
void SetPreviewCharacterExpression(ModelPreview*, s32);
void SetMenuSeasonLabel(CounterLabel*, s32);
void SetMenuDayLabel(SplitLabel*, u16);
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
}

namespace {
Point Position(Agc& graphics, const AgcKey& key) {
    const AgcFrameData* frame = graphics.Frame(key.root, key.group, key.frame);
    Point point = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return point;
}

void Place(ConsoleElement& element, const Point& point, f32 depth) {
    element.SetPosition(&point);
    element.SetDepth(depth);
}

void SetIcon(MenuIcon& icon, const Point& point, f32 depth) {
    SetMenuIconItem(&icon, NoItem);
    Place(icon, point, depth);
    SetMenuIconRotation(&icon, -0.5235988f, 0.2617994f, 0.0f);
    icon.showBackground = false;
}

void SetArrow(IconElement& arrow, Agc& graphics, const AgcKey& key, const Point& point) {
    ConfigureIconElement(&arrow, &graphics, key.root, key.group, key.frame, NULL);
    Place(arrow, point, 900.0f);
}
} // namespace

void SeedMakerMenu::BuildGrid(Agc& graphics, const AgcKey* keys, s32 category) {
    ConfigureConsoleItem(&panel, &graphics, keys[0].root, keys[0].group, keys[0].frame, NULL);
    panel.SetDepth(1000.0f);
    SetArrow(left, graphics, keys[16], Position(graphics, keys[8]));
    SetArrow(right, graphics, keys[17], Position(graphics, keys[9]));
    const Point first = Position(graphics, keys[14]), last = Position(graphics, keys[15]);
    PositionMenuPageLabels(&pageLabel, &first, &last);
    pageLabel.SetDepth(900.0f);

    Place(money, Position(graphics, keys[5]), 900.0f);
    money.visible = false;
    SetMoneyCounterColors(&money, labelWhite, labelBlack);
    SetMoneyCounterValue(&money, gSaveGame->money.amount.value);
    SetClockLabelTime(&clock, gClock);
    const Point period = Position(graphics, keys[13]);
    const Point hour = Position(graphics, keys[6]), minute = Position(graphics, keys[7]);
    clock.periodLabel.SetPosition(&period);
    clock.hourLabel.SetPosition(&hour);
    clock.minuteLabel.SetPosition(&minute);
    clock.SetDepth(900.0f);

    Place(equipped, Position(graphics, keys[10]), 900.0f);
    equipped.showBackground = false;
    SetMenuIconSelected(&equipped, 1);
    const Point zero = {0.0f, 0.0f};
    SetIcon(preview, zero, 640.0f);
    SetMenuIconSpinning(&preview, true);
    const Point grid = Position(graphics, keys[11]);
    for (int i = 0; i < 25; ++i) {
        const Point cell = {grid.x + 24.0f + (i % 5) * 48, grid.y + 24.0f + (i / 5) * 48};
        SetIcon(items[i], cell, 720.0f);
    }

    const Point start = Position(graphics, keys[1]), end = Position(graphics, keys[2]);
    const int width = end.x - start.x, height = end.y - start.y;
    const Point center = {start.x + (width >> 1), start.y + (height >> 1)};
    SetActorModelPreview(&model, 0);
    model.radius = width >= height ? width : height;
    Place(model, center, 720.0f);
    PlayPreviewCharacterMotion(&model, 0, 0.5f);
    SetPreviewCharacterExpression(&model, GetPlayerExpression(player));
    LoadModelPreviewGround(&model);
    SetMenuSeasonLabel(&season, gClock->Season());
    Place(season, Position(graphics, keys[3]), 900.0f);
    SetMenuDayLabel(&day, gClock->Day());
    Place(day, Position(graphics, keys[4]), 900.0f);

    for (int i = 0; i < RucksackButton::Count; ++i) {
        slots[i] = rucksackNavigation[i];
        slots[i].icon = i < 25 ? &items[i] : NULL;
        slots[i].scroll = IgnoreRucksackScroll;
    }
    slots[RucksackButton::Hand].icon = &equipped;
    for (int i = 0; i < 7; ++i) {
        tabs[i].Set(&graphics, 3, i * 2);
        tabs[i].SetDepth(900.0f);
    }
    group = category;
    SelectMenuTab(&categories, group);
    selected = &slots[0];
    SetConsoleItemMovement(&cursor, true, 0.3f);
    Place(cursor, items[0].position, 660.0f);
}

void SeedInMenu::BuildSlots() {
    const AgcKey* keys = frameKeys_Wlp1_0478.entries;
    BuildGrid(seedInputGraphics, keys, 2);
    SetNumberPickerIcon(&quantity, &seedInputGraphics, keys[32].root, keys[32].group, keys[32].frame);
    quantity.centered = true;
    Place(quantity, Position(seedInputGraphics, keys[33]), 680.0f);
}
#else
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameSelection.h"
#include "game/GameTime.h"
#include "game/Rucksack.h"
#include "game/RucksackNavigation.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct StorageTab {
    u8 data[0x84];
};

struct StorageItemIcon {
    u8 data[0x1E8];
    s32 item;
    u8 field1EC[0xE];
    u8 field1FA;
    u8 rest[0x55];
};

struct StorageLayout {
    u8 prefix[0x50];
    RucksackButton buttons[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 entryCount;
    StorageItemIcon inventory[25];
    StorageItemIcon current;
    StorageItemIcon preview;
    u8 background[0x154];
    u8 cursor[0x154];
    u8 field491C[0x4A4C - 0x491C];
    u8 left[0x190];
    u8 right[0x190];
    u8 caption[0x158];
    u8 field4EC4[0x150];
    u8 field5014[0x210];
    u8 field5224[0x94];
    u8 field52B8[0xF4];
    u8 field53AC[0xD0];
    Rucksack* rucksack;
    void* field5480;
    u8* audio;
    s32 mode;
    u32 page;
    u32 row;
    u8 field5494[8];
    s32 action;
    s32 choice;
    s32 previous;
    s32 field54A8;
    u8 field54AC[0x5608 - 0x54AC];
    u8 quantity[0x5B3C - 0x5608];
    bool enteringQuantity;
    u8 field5B3D[0x5B78 - 0x5B3D];
    StorageTab tabs[7];
    u8 tabGroup[0x10];
    s32 item;
    s32 count;
    s32 position;
};

struct StoragePoint {
    f32 x;
    f32 y;
};

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc seedInputGraphics;
extern AgcKeys<34> frameKeys_Wlp1_0478;
void SelectFrame_Wlp1_064CC(AgcFrameSlot*, u32);

// The local storage resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct StorageFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    StorageFrame()
        : table(consoleAgcNodeVtable), resource(&seedInputGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~StorageFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, StoragePoint& point) {
        SelectFrame_Wlp1_064CC(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, StoragePoint*> SetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

typedef Method1<4, 0xC, void, StoragePoint*> GetPosition;

extern "C" {
extern u8* gSaveGame;
extern GameTime* gClock;
extern const u32 labelWhite;
extern const u32 labelBlack;
void SetMoneyCounterColors(void*, u32, u32);
void* SetMoneyCounterValue(void*, s32);
void SetClockLabelTime(void*, GameTime*);
void SetClockPeriodPosition(void*, StoragePoint*);
void SetClockHourPosition(void*, StoragePoint*);
void SetClockMinutePosition(void*, StoragePoint*);
void SetMenuIconItem(void*, s32);
void SetActorModelPreview(void*, s32);
void PlayPreviewCharacterMotion(void*, s32, f32);
s32 GetPlayerExpression(void*);
void SetPreviewCharacterExpression(void*, s32);
void LoadModelPreviewGround(void*);
void SetMenuSeasonLabel(void*, u32);
void SetMenuDayLabel(void*, u16);
void SetNumberPickerIcon(void*, Agc*, u16, u16, u8);
void EnableNumberPickerCentering(void*);
void ConfigureMenuTab(void*, Agc*, s32, u32);
void SelectMenuTab(void*, u32);
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void PositionMenuPageLabels(void*, StoragePoint*, StoragePoint*);
void SetMenuIconRotation(void*, f32, f32, f32);
void SetMenuIconSpinning(void*, s32);
void SetMenuIconSelected(void*, s32);
void SetConsoleItemMovement(void*, u8, f32);
}

static inline void SetIcon(StorageItemIcon* icon, StoragePoint* point, f32 depth) {
    reinterpret_cast<SetPosition*>(icon)->Invoke(point);
    SetMenuIconRotation(icon, -0.5235988f, 0.2617994f, 0.0f);
    reinterpret_cast<SetDepth*>(icon)->Invoke(depth);
}

static inline RucksackButton* FindButton(StorageLayout* self, u32 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (self->entries[i].id == id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

extern "C" void BuildSeedInMenuSlots(StorageLayout* self) {
    StorageFrame frame;
    StoragePoint position, other;
    ConfigureConsoleItem(self->background, &seedInputGraphics, frameKeys_Wlp1_0478.entries[0].root,
                frameKeys_Wlp1_0478.entries[0].group, frameKeys_Wlp1_0478.entries[0].frame, NULL);
    reinterpret_cast<SetDepth*>(self->background)->Invoke(1000.0f);
    ConfigureIconElement(self->left, &seedInputGraphics, frameKeys_Wlp1_0478.entries[16].root,
                frameKeys_Wlp1_0478.entries[16].group, frameKeys_Wlp1_0478.entries[16].frame, NULL);
    frame.Position(8, position);
    reinterpret_cast<SetPosition*>(self->left)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->left)->Invoke(900.0f);
    ConfigureIconElement(self->right, &seedInputGraphics, frameKeys_Wlp1_0478.entries[17].root,
                frameKeys_Wlp1_0478.entries[17].group, frameKeys_Wlp1_0478.entries[17].frame, NULL);
    frame.Position(9, position);
    reinterpret_cast<SetPosition*>(self->right)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->right)->Invoke(900.0f);
    frame.Position(14, position);
    frame.Position(15, other);
    PositionMenuPageLabels(self->caption, &position, &other);
    reinterpret_cast<SetDepth*>(self->caption)->Invoke(900.0f);

    frame.Position(5, position);
    reinterpret_cast<SetPosition*>(self->field4EC4)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->field4EC4)->Invoke(900.0f);
    Field<u8>(self, 0x4FC0) = 0;
    SetMoneyCounterColors(self->field4EC4, labelWhite, labelBlack);
    SetMoneyCounterValue(self->field4EC4, Field<s32>(gSaveGame, 0x11A18));
    SetClockLabelTime(self->field5014, gClock);
    frame.Position(13, position);
    SetClockPeriodPosition(self->field5014, &position);
    frame.Position(6, position);
    SetClockHourPosition(self->field5014, &position);
    frame.Position(7, position);
    SetClockMinutePosition(self->field5014, &position);
    reinterpret_cast<SetDepth*>(self->field5014)->Invoke(900.0f);
    frame.Position(10, position);
    reinterpret_cast<SetPosition*>(&self->current)->Invoke(&position);
    reinterpret_cast<SetDepth*>(&self->current)->Invoke(900.0f);
    self->current.field1FA = 0;
    SetMenuIconSelected(&self->current, 1);
    SetMenuIconItem(&self->preview, 0);
    StoragePoint preview = {0.0f, 0.0f};
    SetIcon(&self->preview, &preview, 640.0f);
    self->preview.field1FA = 0;
    SetMenuIconSpinning(&self->preview, 1);

    frame.Position(11, position);
    int x = position.x;
    int y = position.y;
    frame.Position(12, position);
    x += 24.0f;
    y += 24.0f;
    for (u32 i = 0; i < 25; ++i) {
        SetMenuIconItem(&self->inventory[i], 0);
        StoragePoint cell = {0.0f, 0.0f};
        cell.x = x + static_cast<int>(i % 5) * 48;
        cell.y = y + static_cast<int>(i / 5) * 48;
        SetIcon(&self->inventory[i], &cell, 720.0f);
        self->inventory[i].field1FA = 0;
    }

    frame.Position(1, position);
    int left = position.x;
    int top = position.y;
    frame.Position(2, position);
    int width = static_cast<int>(position.x) - left;
    int height = static_cast<int>(position.y) - top;
    SetActorModelPreview(self->field53AC, 0);
    Field<f32>(self, 0x5474) = width >= height ? width : height;
    StoragePoint center = {0.0f, 0.0f};
    center.x = left + (width >> 1);
    center.y = top + (height >> 1);
    reinterpret_cast<SetPosition*>(self->field53AC)->Invoke(&center);
    reinterpret_cast<SetDepth*>(self->field53AC)->Invoke(720.0f);
    PlayPreviewCharacterMotion(self->field53AC, 0, 0.5f);
    SetPreviewCharacterExpression(self->field53AC, GetPlayerExpression(gSaveGame + 0x11B80));
    LoadModelPreviewGround(self->field53AC);
    SetMenuSeasonLabel(self->field5224, gClock->Season());
    frame.Position(3, position);
    reinterpret_cast<SetPosition*>(self->field5224)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->field5224)->Invoke(900.0f);
    SetMenuDayLabel(self->field52B8, gClock->Day());
    frame.Position(4, position);
    reinterpret_cast<SetPosition*>(self->field52B8)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->field52B8)->Invoke(900.0f);
    frame.Position(33, position);
    SetNumberPickerIcon(self->quantity, &seedInputGraphics, frameKeys_Wlp1_0478.entries[32].root,
                frameKeys_Wlp1_0478.entries[32].group, frameKeys_Wlp1_0478.entries[32].frame);
    EnableNumberPickerCentering(self->quantity);
    reinterpret_cast<SetPosition*>(self->quantity)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->quantity)->Invoke(680.0f);

    for (int i = 0; i < RucksackButton::Count; ++i) {
        self->buttons[i] = rucksackNavigation[i];
        self->buttons[i].icon = NULL;
        self->buttons[i].scroll = IgnoreRucksackScroll;
    }
    RucksackButton* grid = FindButton(self, 0);
    for (int i = 0; i < 25; ++i) {
        grid->icon = &self->inventory[i];
        ++grid;
    }
    RucksackButton* extra = FindButton(self, 25);
    for (int i = 0; i < 7; ++i) {
        extra->icon = NULL;
        ++extra;
    }
    FindButton(self, 32)->icon = &self->current;
    for (u32 i = 0; i < 7; ++i) {
        ConfigureMenuTab(&self->tabs[i], &seedInputGraphics, 3, i * 2);
        reinterpret_cast<SetDepth*>(&self->tabs[i])->Invoke(900.0f);
        FindButton(self, 25 + i)->icon = NULL;
    }
    self->page = 2;
    SelectMenuTab(self->tabGroup, self->page);
    self->selected = FindButton(self, 0);
    reinterpret_cast<GetPosition*>(self->selected->icon)->Invoke(&position);
    SetConsoleItemMovement(self->cursor, 1, 0.3f);
    reinterpret_cast<SetPosition*>(self->cursor)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->cursor)->Invoke(660.0f);
}
#endif
