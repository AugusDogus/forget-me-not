#ifdef AWL_HOST
#include "game/FrameSelection.h"
#include "wlp1/SeedMakerMenus.h"

extern AgcKeys<32> frameKeys_Wlp1_0668;
extern "C" Agc cropOutputGraphics;

void CropOutMenu::BuildSlots() {
    BuildGrid(cropOutputGraphics, frameKeys_Wlp1_0668.entries, 3);
}
#else
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/Field.h"
#include "game/RucksackNavigation.h"
#include "game/Virtual.h"

struct InventoryIcon {
    u8 data[0x1E8];
    s32 item;
    s32 slot;
    u8 field1F0[0xA];
    u8 field1FA;
    u8 field1FB[0x55];
};

struct InventoryLayout {
    u8 prefix[0x50];
    RucksackButton buttons[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 entryCount;
    InventoryIcon inventory[25];
    InventoryIcon current;
    InventoryIcon preview;
    u8 background[0x154];
    u8 cursor[0x154];
    u8 field491C[0x4A4C - 0x491C];
    u8 left[0x190];
    u8 right[0x190];
    u8 caption[0x158];
    u8 money[0x150];
    u8 clock[0x210];
    u8 season[0x94];
    u8 day[0xF4];
    u8 display[0xC8];
    f32 displaySize;
    u8 field5478[0x14];
    s32 page;
    u8 field5490[0x24];
    u8 tabs[7][0x84];
    u8 pageSelector[0x10];
};

struct InventoryPoint {
    f32 x;
    f32 y;
};

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc cropOutputGraphics;
extern AgcKeys<32> frameKeys_Wlp1_0668;
void SelectFrame_Wlp1_0821C(AgcFrameSlot*, u32);

// The local inventory resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct InventoryFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    InventoryFrame()
        : table(consoleAgcNodeVtable), resource(&cropOutputGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~InventoryFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, InventoryPoint& point) {
        SelectFrame_Wlp1_0821C(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, InventoryPoint*> SetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

typedef Method1<4, 0xC, void, InventoryPoint*> GetPosition;

extern "C" {
extern const u32 labelWhite;
extern const u32 labelBlack;
extern u8* gSaveGame;
void SetMoneyCounterColors(void*, u32, u32);
void* SetMoneyCounterValue(void*, s32);
void SetClockLabelTime(void*, GameClock*);
void SetClockPeriodPosition(void*, InventoryPoint*);
void SetClockHourPosition(void*, InventoryPoint*);
void SetClockMinutePosition(void*, InventoryPoint*);
void SetActorModelPreview(void*, s32);
void PlayPreviewCharacterMotion(void*, s32, f32);
s32 GetPlayerExpression(void*);
void SetPreviewCharacterExpression(void*, s32);
void LoadModelPreviewGround(void*);
void SetMenuSeasonLabel(void*, u32);
void SetMenuDayLabel(void*, u16);
void ConfigureMenuTab(void*, Agc*, u32, u32);
void SelectMenuTab(void*, s32);
void SetMenuIconItem(void*, s32);
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void PositionMenuPageLabels(void*, InventoryPoint*, InventoryPoint*);
void SetMenuIconRotation(void*, f32, f32, f32);
void SetMenuIconSpinning(void*, s32);
void SetMenuIconSelected(void*, s32);
void SetConsoleItemMovement(void*, u8, f32);
}

static inline void SetIcon(InventoryIcon* icon, InventoryPoint* point, f32 depth) {
    reinterpret_cast<SetPosition*>(icon)->Invoke(point);
    SetMenuIconRotation(icon, -0.5235988f, 0.2617994f, 0.0f);
    reinterpret_cast<SetDepth*>(icon)->Invoke(depth);
}

static inline RucksackButton* FindButton(InventoryLayout* self, u32 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (self->entries[i].id == id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

extern "C" void BuildCropOutMenuSlots(InventoryLayout* self) {
    InventoryFrame frame;
    InventoryPoint position, other;
    ConfigureConsoleItem(self->background, &cropOutputGraphics, frameKeys_Wlp1_0668.entries[0].root,
                frameKeys_Wlp1_0668.entries[0].group, frameKeys_Wlp1_0668.entries[0].frame, NULL);
    reinterpret_cast<SetDepth*>(self->background)->Invoke(1000.0f);
    ConfigureIconElement(self->left, &cropOutputGraphics, frameKeys_Wlp1_0668.entries[16].root,
                frameKeys_Wlp1_0668.entries[16].group, frameKeys_Wlp1_0668.entries[16].frame, NULL);
    frame.Position(8, position);
    reinterpret_cast<SetPosition*>(self->left)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->left)->Invoke(900.0f);
    ConfigureIconElement(self->right, &cropOutputGraphics, frameKeys_Wlp1_0668.entries[17].root,
                frameKeys_Wlp1_0668.entries[17].group, frameKeys_Wlp1_0668.entries[17].frame, NULL);
    frame.Position(9, position);
    reinterpret_cast<SetPosition*>(self->right)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->right)->Invoke(900.0f);
    frame.Position(14, position);
    frame.Position(15, other);
    PositionMenuPageLabels(self->caption, &position, &other);
    reinterpret_cast<SetDepth*>(self->caption)->Invoke(900.0f);

    frame.Position(5, position);
    reinterpret_cast<SetPosition*>(self->money)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->money)->Invoke(900.0f);
    self->money[0xFC] = 0;
    SetMoneyCounterColors(self->money, labelWhite, labelBlack);
    SetMoneyCounterValue(self->money, Field<s32>(gSaveGame, 0x11A18));
    SetClockLabelTime(self->clock, gClock);
    frame.Position(13, position);
    SetClockPeriodPosition(self->clock, &position);
    frame.Position(6, position);
    SetClockHourPosition(self->clock, &position);
    frame.Position(7, position);
    SetClockMinutePosition(self->clock, &position);
    reinterpret_cast<SetDepth*>(self->clock)->Invoke(900.0f);

    frame.Position(10, position);
    reinterpret_cast<SetPosition*>(&self->current)->Invoke(&position);
    reinterpret_cast<SetDepth*>(&self->current)->Invoke(900.0f);
    self->current.field1FA = 0;
    SetMenuIconSelected(&self->current, 1);
    SetMenuIconItem(&self->preview, 0);
    InventoryPoint preview = {0.0f, 0.0f};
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
        InventoryPoint cell = {0.0f, 0.0f};
        cell.x = x + static_cast<int>(i % 5) * 48;
        cell.y = y + static_cast<int>(i / 5) * 48;
        SetIcon(&self->inventory[i], &cell, 720.0f);
        self->inventory[i].field1FA = 0;
    }

    frame.Position(1, position);
    int left = position.x;
    int top = position.y;
    frame.Position(2, position);
    int width = (int)position.x - left;
    int height = (int)position.y - top;
    SetActorModelPreview(self->display, 0);
    self->displaySize = width >= height ? width : height;
    InventoryPoint center = {0.0f, 0.0f};
    center.x = left + (width >> 1);
    center.y = top + (height >> 1);
    reinterpret_cast<SetPosition*>(self->display)->Invoke(&center);
    reinterpret_cast<SetDepth*>(self->display)->Invoke(720.0f);
    PlayPreviewCharacterMotion(self->display, 0, 0.5f);
    SetPreviewCharacterExpression(self->display, GetPlayerExpression(gSaveGame + 0x11B80));
    LoadModelPreviewGround(self->display);

    SetMenuSeasonLabel(self->season, gClock->Season());
    frame.Position(3, position);
    reinterpret_cast<SetPosition*>(self->season)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->season)->Invoke(900.0f);
    SetMenuDayLabel(self->day, gClock->Day());
    frame.Position(4, position);
    reinterpret_cast<SetPosition*>(self->day)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->day)->Invoke(900.0f);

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
        ConfigureMenuTab(self->tabs[i], &cropOutputGraphics, 3, 2 * i);
        reinterpret_cast<SetDepth*>(self->tabs[i])->Invoke(900.0f);
        FindButton(self, i + 25)->icon = NULL;
    }
    self->page = 3;
    SelectMenuTab(self->pageSelector, self->page);
    self->selected = FindButton(self, 0);
    reinterpret_cast<GetPosition*>(self->selected->icon)->Invoke(&position);
    SetConsoleItemMovement(self->cursor, 1, 0.3f);
    reinterpret_cast<SetPosition*>(self->cursor)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->cursor)->Invoke(660.0f);
}
#endif
