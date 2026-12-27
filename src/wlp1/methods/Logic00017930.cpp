#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "wlp1/ShopTabs.h"

extern "C" {
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemFirstOverlay(ConsoleItem*, s32);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
}

static void SetSprite(ConsoleItem& item, u32 index, AgcFrame* frame) {
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[index];
    ConfigureConsoleItem(&item, &registerGraphics, key.root, key.group, key.frame, frame);
}

static void SetArrow(IconElement& arrow, u32 index, u32 position) {
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[index];
    ConfigureIconElement(&arrow, &registerGraphics, key.root, key.group, key.frame, NULL);
    Register::Place(arrow, position);
}

extern "C" void InitializeShopMenuLayout(ShopMenu* self) {
    AgcFrame frame(&registerGraphics);
    SetSprite(self->background, 0, NULL);
    self->background.SetDepth(1000.0f);

    ConsoleItem* captions[] = {&self->frame, &self->mask, &self->highlight};
    ConsoleItem* commands[] = {&self->first, &self->second, &self->third};
    MoneyCounter* counters[] = {&self->money, &self->price, &self->total};
    for (int i = 0; i < 3; ++i) {
        SetSprite(*captions[i], 16 + i, NULL);
        Register::Place(*captions[i], 6 + i);
    }
    for (int i = 0; i < 3; ++i) {
        SetSprite(*commands[i], 19 + i, &frame);
        commands[i]->SetDepth(900.0f);
        SetConsoleItemFirstOverlay(commands[i], 1);
    }
    SetArrow(self->left, 29, 13);
    SetArrow(self->right, 30, 14);
    SetSprite(self->picture, 22, &frame);
    self->picture.SetDepth(900.0f);
    for (int i = 0; i < 3; ++i) {
        Register::Place(*counters[i], 3 + i);
        counters[i]->visible = false;
    }
    const AgcKey& tab = frameKeys_Wlp1_11DC.entries[23];
    for (int i = 0; i < 3; ++i) {
        self->tabs[i].Set(&registerGraphics, tab.root, tab.group + i * 2);
        self->tabs[i].SetDepth(900.0f);
    }

    Point position = Register::Position(15);
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[31];
    SetNumberPickerIcon(&self->picker, &registerGraphics, key.root, key.group, key.frame);
    self->picker.centered = true;
    self->picker.SetPosition(&position);
    self->picker.SetDepth(800.0f);

    const Point grid = Register::Position(1);
    for (int i = 0; i < 32; ++i) {
        Point cell = {grid.x + 24.0f + (i % 8) * 48, grid.y + 24.0f + (i / 8) * 48};
        self->icons[i].SetPosition(&cell);
        self->icons[i].SetDepth(900.0f);
        self->icons[i].showBackground = false;
    }
    self->cursor.SetDepth(660.0f);
    SetConsoleItemMovement(&self->cursor, true, 0.3f);

    if (gSaveGame->eventFlags.completed.Test(0x135)) {
        self->Find(34)->widget = &self->first;
    }
    self->Find(35)->widget = &self->second;
    self->Find(36)->widget = &self->third;
    for (int i = 0; i < 3; ++i) {
        self->Find(40 + i)->widget = captions[i];
        self->Find(37 + i)->widget = &self->tabs[i];
    }
    ShopButton* cells = self->Find(0);
    for (int i = 0; i < 32; ++i) {
        cells[i].widget = &self->icons[i];
    }
    self->current = cells;

    GameClock* clock = GameClock::Instance();
    self->year = self->lastYear = clock->Year();
    self->season = self->lastSeason = clock->Season();
    self->day = self->lastDay = clock->Day();
}
#else
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/FrameSelection.h"
#include "game/PackedArray.h"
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

struct InventoryOption {
    u8 id;
    void* widget;
    u8 up, down, left, right;
    void (*confirm)(void*);
    void (*cancel)(void*);
    void (*buttonX)(void*);
    void (*buttonY)(void*);
    void (*buttonZ)(void*);
    void (*previousPage)(void*);
    void (*nextPage)(void*);
    void (*category)(void*, s32);
    void (*focus)(void*, void*, bool);
    u8 flags;
    u16 message;
    u16 help;

    void Copy(const InventoryOption& other) {
        id = other.id;
        widget = other.widget;
        up = other.up;
        down = other.down;
        left = other.left;
        right = other.right;
        confirm = other.confirm;
        cancel = other.cancel;
        buttonX = other.buttonX;
        buttonY = other.buttonY;
        buttonZ = other.buttonZ;
        previousPage = other.previousPage;
        nextPage = other.nextPage;
        category = other.category;
        focus = other.focus;
        flags = other.flags;
        message = other.message;
        help = other.help;
    }
};

struct InventoryCell {
    u8 prefix[0x1FA];
    u8 state;
    u8 suffix[0x55];
};

struct InventoryCategory {
    u8 data[0x84];
};

struct InventoryLayout {
    u8 prefix[0x50];
    InventoryOption entries[43];
    InventoryOption* table;
    u32 count;
    InventoryOption* current;
    u8 data[0x27AC - 0x9C4];
    InventoryCell cells[32];
    InventoryCategory categories[3];

    InventoryOption* Find(u8 id) {
        InventoryOption* option;
        for (u32 i = 0; i < count; i++) {
            option = &table[i];
            if (option->id == id) {
                return option;
            }
        }
        return NULL;
    }
};

extern const AgcKeys<32> frameKeys_Wlp1_11DC;
extern "C" {
extern const InventoryOption lbl_2_rodata_874[];
extern u8* gSaveGame;
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, InventoryFrame*);
void SetConsoleItemFirstOverlay(void*, s32);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, InventoryFrame*);
void ConfigureMenuTab(void*, Agc*, u16, s32);
void SetNumberPickerIcon(void*, Agc*, u16, u16, u8);
void EnableNumberPickerCentering(void*);
void SetConsoleItemMovement(void*, u8, f32);
}

static inline void SetSprite(void* widget, u32 index, InventoryFrame* parent) {
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[index];
    ConfigureConsoleItem(widget, &registerGraphics, key.root, key.group, key.frame, parent);
}

static inline void SetArrow(void* widget, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[index];
    ConfigureIconElement(widget, &registerGraphics, key.root, key.group, key.frame, NULL);
}

static inline void SetPosition(void* widget, InventoryPosition& point) {
    reinterpret_cast<SetInventoryPosition*>(widget)->Invoke(&point);
}

static inline void SetDepth(void* widget, f32 depth) {
    reinterpret_cast<SetInventoryDepth*>(widget)->Invoke(depth);
}

static inline void Place(InventoryFrame& frame, u32 index, void* widget, InventoryPosition& point) {
    frame.Position(index, point);
    SetPosition(widget, point);
    SetDepth(widget, 900.0f);
}

enum CalendarField { Year, Season, Day };

static inline u32 CurrentDate(GameClock* clock, CalendarField field) {
    u32 year = clock->Year();
    u32 season = clock->Season();
    u32 day = clock->Day();
    return field == Year ? year : field == Season ? season : day;
}

extern "C" void InitializeShopMenuLayout(u8* self) {
    InventoryFrame frame(&registerGraphics);
    InventoryPosition point;
    InventoryPosition offset;
    InventoryLayout* menu = reinterpret_cast<InventoryLayout*>(self);

    for (u32 i = 0; i < 43; i++) {
        menu->entries[i].Copy(lbl_2_rodata_874[i]);
    }

    SetSprite(self + 0x9F4, 0, NULL);
    SetDepth(self + 0x9F4, 1000.0f);
    SetSprite(self + 0x1264, 16, NULL);
    Place(frame, 6, self + 0x1264, point);
    SetSprite(self + 0x13B8, 17, NULL);
    Place(frame, 7, self + 0x13B8, point);
    SetSprite(self + 0x150C, 18, NULL);
    Place(frame, 8, self + 0x150C, point);

    SetSprite(self + 0xB48, 19, &frame);
    SetDepth(self + 0xB48, 900.0f);
    SetConsoleItemFirstOverlay(self + 0xB48, 1);
    SetSprite(self + 0xC9C, 20, &frame);
    SetDepth(self + 0xC9C, 900.0f);
    SetConsoleItemFirstOverlay(self + 0xC9C, 1);
    SetSprite(self + 0xDF0, 21, &frame);
    SetDepth(self + 0xDF0, 900.0f);
    SetConsoleItemFirstOverlay(self + 0xDF0, 1);

    SetArrow(self + 0xF44, 29);
    Place(frame, 13, self + 0xF44, offset);
    SetArrow(self + 0x10D4, 30);
    Place(frame, 14, self + 0x10D4, offset);
    SetSprite(self + 0x2438, 22, &frame);
    SetDepth(self + 0x2438, 900.0f);

    Place(frame, 3, self + 0x1660, point);
    Field<u8>(self, 0x175C) = 0;
    Place(frame, 4, self + 0x17B0, point);
    Field<u8>(self, 0x18AC) = 0;
    Place(frame, 5, self + 0x1900, point);
    s32 i;
    Field<u8>(self, 0x19FC) = i = 0;
    for (; i < 3U; i++) {
        const AgcKey& tab = frameKeys_Wlp1_11DC.entries[23];
        ConfigureMenuTab(&menu->categories[i], &registerGraphics, tab.root, tab.group + i * 2);
        SetDepth(&menu->categories[i], 900.0f);
    }

    frame.Position(15, point);
    const AgcKey& key = frameKeys_Wlp1_11DC.entries[31];
    SetNumberPickerIcon(self + 0x1EC8, &registerGraphics, key.root, key.group, key.frame);
    EnableNumberPickerCentering(self + 0x1EC8);
    SetPosition(self + 0x1EC8, point);
    SetDepth(self + 0x1EC8, 800.0f);

    frame.Position(1, point);
    point.x += 24.0f;
    point.y += 24.0f;
    SelectFrame_Wlp1_1BFD0(reinterpret_cast<AgcFrameSlot*>(&frame), 2);
    for (i = 0; i < 4; i++) {
        for (s32 col = 0; col < 8; col++) {
            s32 index = col + i * 8;
            offset.x = point.x + col * 48;
            offset.y = point.y + i * 48;
            SetPosition(&menu->cells[index], offset);
            SetDepth(&menu->cells[index], 900.0f);
            menu->cells[index].state = 0;
        }
    }
    SetDepth(self + 0x1A50, 660.0f);
    SetConsoleItemMovement(self + 0x1A50, 1, 0.3f);
    if (Field<PackedArray>(gSaveGame, 0x120A4).Get(0x135)) {
        menu->Find(34)->widget = self + 0xB48;
    }
    menu->Find(35)->widget = self + 0xC9C;
    menu->Find(36)->widget = self + 0xDF0;
    menu->Find(40)->widget = self + 0x1264;
    menu->Find(41)->widget = self + 0x13B8;
    menu->Find(42)->widget = self + 0x150C;
    InventoryOption* tabs = menu->Find(37);
    for (u32 tab = 0; tab < 3; tab++) {
        (tabs++)->widget = &menu->categories[tab];
    }
    InventoryOption* cells = menu->Find(0);
    for (u32 cell = 0; cell < 32; cell++) {
        (cells++)->widget = &menu->cells[cell];
    }
    menu->current = menu->Find(0);
    GameClock* clock = GameClock::Instance();
    Field<u32>(self, 0x7998) = CurrentDate(clock, Year);
    Field<u32>(self, 0x799C) = CurrentDate(clock, Season);
    Field<u32>(self, 0x79A0) = CurrentDate(clock, Day);
    Field<u32>(self, 0x79A4) = Field<u32>(self, 0x7998);
    Field<u32>(self, 0x79A8) = Field<u32>(self, 0x799C);
    Field<u32>(self, 0x79AC) = Field<u32>(self, 0x79A0);
}
#endif
