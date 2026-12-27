#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "wlp1/ShopTabs.h"

extern "C" {
MenuTextBuffer* CopyConsoleYearLabel(MenuTextBuffer*, u16);
void CopyMenuLabelText(MenuTextLabel*, const MenuTextBuffer*);
void SetMenuSeasonLabelColors(CounterLabel*, u32, u32);
void SetMenuSeasonLabel(CounterLabel*, s32);
void SetMenuDayNumberColors(SplitLabel*, u32, u32);
void SetMenuDaySuffixColors(SplitLabel*, u32, u32);
void SetMenuDayLabel(SplitLabel*, u16);
}

static void SetSeason(CounterLabel& label, u32 position, s32 season) {
    Register::Place(label, position);
    SetMenuSeasonLabelColors(&label, labelWhite, labelBlack);
    SetMenuSeasonLabel(&label, season);
}

extern "C" void ShowDailyRegisterTab(ShopMenu* self) {
    self->Find(32)->widget = NULL;
    self->Find(33)->widget = &self->dayLabel;
    SetSeason(self->seasonLabel, 11, gClock->Season());
    Register::Place(self->dayLabel, 12);
    SetMenuDayNumberColors(&self->dayLabel, labelWhite, labelBlack);
    SetMenuDaySuffixColors(&self->dayLabel, labelWhite, labelBlack);
    SetMenuDayLabel(&self->dayLabel, self->day);
    Register::RefreshTab(self, Register::Daily);
}

extern "C" void ShowSeasonalRegisterTab(ShopMenu* self) {
    self->Find(32)->widget = &self->yearLabel;
    self->Find(33)->widget = &self->seasonLabel;
    TemporaryMenuText text;
    CopyMenuLabelText(&self->yearLabel, CopyConsoleYearLabel(&text, self->year));
    const Point position = Register::Position(9);
    self->yearLabel.SetPosition(&position);
    SetSeason(self->seasonLabel, 10, self->season);
    Register::RefreshTab(self, Register::Seasonal);
}
#else
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/Virtual.h"

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc registerGraphics;
void SelectFrame_Wlp1_1BFD0(AgcFrameSlot*, u32);

struct InventoryPosition {
    f32 x, y;
};

struct InventoryFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    InventoryFrame(Agc* agc)
        : table(consoleAgcNodeVtable), resource(agc), position(origin), scale(unitScaleVector) {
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

    void Position(u32 index, InventoryPosition& point) {
        SelectFrame_Wlp1_1BFD0(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, InventoryPosition*> SetInventoryPosition;
typedef Method1<4, 0x10, void, f32> SetInventoryDepth;

struct InventorySlot {
    u8 id;
    void* widget;
    u8 actions[0x30];
};

static inline InventorySlot* FindSlot(void* self, u8 id) {
    InventorySlot* slot;
    for (u32 i = 0; i < Field<u32>(self, 0x9BC); i++) {
        slot = &Field<InventorySlot*>(self, 0x9B8)[i];
        if (slot->id == id) {
            return slot;
        }
    }
    return NULL;
}

extern "C" {
void SelectRegisterButton(void*, s32);
void UpdateRegisterPageArrows(void*);
void BuildRegisterRecords(void*, s32, s32, s32);
void RefreshRegisterPageIcons(void*);
void RefreshRegisterTotals(void*);
void SelectMenuTab(void*, s32);
}

struct CategoryText {
    u32* table;
    u32 capacity;
    u8* data;
};

extern "C" {
extern const u32 labelWhite;
extern const u32 labelBlack;
void ConstructTemporaryTextBuffer(CategoryText*);
void DestroyTemporaryTextBuffer(CategoryText*, s16);
CategoryText* CopyConsoleYearLabel(CategoryText*, u16);
void CopyMenuLabelText(void*, CategoryText*);
void SetMenuSeasonLabelColors(void*, u32, u32);
void SetMenuSeasonLabel(void*, s32);
void SetMenuDayNumberColors(void*, u32, u32);
void SetMenuDaySuffixColors(void*, u32, u32);
void SetMenuDayLabel(void*, u16);
}

static inline void RefreshInventory(u8* self, s32 category) {
    Field<s32>(self, 0x7994) = category;
    SelectMenuTab(self + 0x7338, Field<s32>(self, 0x7994));
    Field<s32>(self, 0x7990) = 0;
    BuildRegisterRecords(self, Field<s32>(self, 0x79A4), Field<s32>(self, 0x79A8), Field<s32>(self, 0x79AC));
    RefreshRegisterPageIcons(self);
    SelectRegisterButton(self, *Field<u8*>(self, 0x9C0));
    RefreshRegisterTotals(self);
    UpdateRegisterPageArrows(self);
}

extern "C" void ShowDailyRegisterTab(u8* self) {
    FindSlot(self, 32)->widget = NULL;
    FindSlot(self, 33)->widget = self + 0x26B8;
    InventoryFrame frame(&registerGraphics);
    CategoryText text;
    ConstructTemporaryTextBuffer(&text);
    u16 season = gClock->Season();
    InventoryPosition point;
    frame.Position(11, point);
    reinterpret_cast<SetInventoryPosition*>(self + 0x2624)->Invoke(&point);
    reinterpret_cast<SetInventoryDepth*>(self + 0x2624)->Invoke(900.0f);
    SetMenuSeasonLabelColors(self + 0x2624, labelWhite, labelBlack);
    SetMenuSeasonLabel(self + 0x2624, season);
    frame.Position(12, point);
    reinterpret_cast<SetInventoryPosition*>(self + 0x26B8)->Invoke(&point);
    reinterpret_cast<SetInventoryDepth*>(self + 0x26B8)->Invoke(900.0f);
    SetMenuDayNumberColors(self + 0x26B8, labelWhite, labelBlack);
    SetMenuDaySuffixColors(self + 0x26B8, labelWhite, labelBlack);
    SetMenuDayLabel(self + 0x26B8, Field<s32>(self, 0x79AC));
    RefreshInventory(self, 0);
    DestroyTemporaryTextBuffer(&text, -1);
}

extern "C" void ShowSeasonalRegisterTab(u8* self) {
    FindSlot(self, 32)->widget = self + 0x258C;
    FindSlot(self, 33)->widget = self + 0x2624;
    InventoryFrame frame(&registerGraphics);
    CategoryText text;
    ConstructTemporaryTextBuffer(&text);
    CopyMenuLabelText(self + 0x258C, CopyConsoleYearLabel(&text, Field<s32>(self, 0x79A4)));
    InventoryPosition point;
    frame.Position(9, point);
    reinterpret_cast<SetInventoryPosition*>(self + 0x258C)->Invoke(&point);
    frame.Position(10, point);
    reinterpret_cast<SetInventoryPosition*>(self + 0x2624)->Invoke(&point);
    reinterpret_cast<SetInventoryDepth*>(self + 0x2624)->Invoke(900.0f);
    SetMenuSeasonLabelColors(self + 0x2624, labelWhite, labelBlack);
    SetMenuSeasonLabel(self + 0x2624, Field<s32>(self, 0x79A8));
    RefreshInventory(self, 1);
    DestroyTemporaryTextBuffer(&text, -1);
}
#endif
