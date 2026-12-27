#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "wlp1/ShopMenu.h"

extern "C" {
extern const ShopButton inventoryButtons[ShopMenu::ButtonCount];
void ResetMenuAudio();
void InitializeShopMenu(ShopMenu*);
void FormatRegisterSeasonLabels(ShopMenu*);
s32 UpdateShopMenu(ShopMenu*);
}

ShopMenu::ShopMenu()
    : current(NULL), left(1, NULL, 0, 0, 0, NULL), right(1, NULL, 0, 0, 0, NULL),
      money(12, 500.0f), price(12, 500.0f), total(12, 500.0f), yearLabel(0), seasonLabel(0),
      dayLabel(3, 0), selector(tabs, 3), ledger(&gSaveGame->ledger), audio(gSoundManager), state(0),
      records(NULL), count(0), page(0), category(Register::Daily), lastYear(0), lastSeason(0),
      lastDay(0), year(0), season(0), day(0), result(), finished(false) {
    for (u32 i = 0; i < ButtonCount; ++i) entries[i] = inventoryButtons[i];
    result.current = result.next = 0x20;
    ResetMenuAudio();
    InitializeShopMenu(this);
    FormatRegisterSeasonLabels(this);
}

ShopMenu::~ShopMenu() {
    delete[] records;
}

s32 ShopMenu::BeginUpdate(u32) {
    return UpdateShopMenu(this);
}

#else
#include "game/Agc.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct ShopMenu;

extern "C" {
extern u8* gSaveGame;
extern void* gSoundManager;
void SelectMenuTab(void*, s32);
void ResetMenuAudio();
void InitializeShopMenu(ShopMenu*);
void FormatRegisterSeasonLabels(ShopMenu*);
}

struct MenuRequest;

struct ShopDialog {
    ShopDialog();
    virtual ~ShopDialog();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual s32 HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    u8 data[0x1C];
};

struct ShopEntry {
    u8 data[0x38];
};

struct ShopList {
    ShopEntry storage[43];
    ShopEntry* entries;
    s32 count;
    s32 state;

    ShopList() : entries(storage), count(43) {}
};

struct MenuText {
    MenuText();
    ~MenuText();
    u8 data[12];
};

struct MenuPicture : VirtualPrefix<4> {
    MenuPicture(Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
                void* target = NULL);
    virtual ~MenuPicture();
    u8 data[0x14C];
};

struct MenuArrow {
    MenuArrow(s32 type, Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
              void* target = NULL);
    ~MenuArrow();
    u8 data[0x190];
};

template <int Pass> struct MenuDraw : DrawTask {
    virtual ~MenuDraw() {}
    virtual s32 Draw(u32);

    u32 data;
};

struct CounterBackground {
    virtual ~CounterBackground() {}

    u8 data[12];
    AgcGroup group;
    AgcAnimation animation;
};

struct CounterTextBase {
    virtual ~CounterTextBase() {}
};

struct CounterText : CounterTextBase {
    virtual ~CounterText() {}

    u8 data[0x70];
};

struct MenuCounter : VirtualPrefix<4> {
    MenuCounter(s32 digits, f32 depth);

    virtual ~MenuCounter() {}

    CounterBackground background;
    CounterText text;
    MenuDraw<0> back;
    MenuDraw<1> front;
};

struct MenuCaption {
    MenuCaption(s32 type = 0);
    ~MenuCaption();
    u8 data[0x98];
};

struct MenuLabelStyle {
    virtual ~MenuLabelStyle() {}

    u8 data[0x5C];
};

struct MenuLabelBase : MenuPicture {
    virtual ~MenuLabelBase() {}

    MenuText text;
    MenuCaption caption;
    MenuLabelStyle style;
    MenuDraw<2> draw;
};

struct MenuLabel : MenuLabelBase {
    MenuLabel();

    virtual ~MenuLabel() {}

    MenuText label;
    u32 data;
};

struct MenuPanel {
    MenuPanel();
    ~MenuPanel();
    u8 data[0x1F4];
};

struct MenuCursor {
    MenuCursor();
    ~MenuCursor();
    u8 data[0x570];
};

struct MenuSeason {
    MenuSeason(s32 type);
    ~MenuSeason();
    u8 data[0x94];
};

struct MenuDay {
    MenuDay(s32 digits, s32 type);
    ~MenuDay();
    u8 data[0xF4];
};

struct MenuIcon {
    MenuIcon();
    ~MenuIcon();
    u8 data[0x250];
};

struct MenuTab {
    MenuTab();
    ~MenuTab();
    u8 data[0x84];
};

struct MenuTabSelector {
    MenuTabSelector(MenuTab* items, s32 size) : tabs(items), count(size), index(0) {
        SelectMenuTab(this, index);
    }

    virtual ~MenuTabSelector() {}

    MenuTab* tabs;
    s32 count;
    s32 index;
};

struct MenuInventory {
    MenuInventory(s32 type);
    ~MenuInventory();
    u8 data[0x324];
};

struct MenuStorage {
    MenuStorage(s32 type);
    ~MenuStorage();
    u8 data[0x310];
};

struct ShopItem {
    ~ShopItem();
    u8 data[12];
};

struct ShopMenu : Task, virtual ShopDialog {
    ShopMenu();
    virtual ~ShopMenu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);
    virtual void Open(s32, s32, s32, s32);
    virtual s32 HandleInput(u32, u32);

    ShopList list;
    MenuText names[4];
    MenuPicture background, first, second, third;
    MenuArrow left, right;
    MenuPicture frame, mask, highlight;
    MenuCounter money, price, total;
    MenuLabel label;
    MenuPanel panel;
    MenuCursor cursor;
    MenuPicture picture;
    MenuCaption caption;
    MenuSeason season;
    MenuDay day;
    MenuIcon icons[32];
    MenuTab tabs[3];
    MenuTabSelector selector;
    u8* storage;
    MenuInventory inventory;
    MenuStorage stock;
    void* audio;
    s32 count;
    ShopItem* items;
    s32 index, page, row, column;
    s32 state, mode, quantity;
    s32 x, y, width, height;
    s32 selection;
    s32 offsets[3];
    u8 active;
};

ShopMenu::ShopMenu()
    : left(1), right(1), money(12, 500.0f), price(12, 500.0f), total(12, 500.0f), season(0),
      day(3, 0), selector(tabs, 3), storage(gSaveGame + 0x1578), inventory(1), stock(1),
      audio(gSoundManager), count(0), items(NULL), index(0), page(0), row(0), column(0), state(0),
      mode(0), quantity(0), x(0), y(0), width(32), height(32), selection(0) {
    offsets[0] = offsets[1] = offsets[2] = 0;
    active = 0;
    ResetMenuAudio();
    InitializeShopMenu(this);
    FormatRegisterSeasonLabels(this);
}

ShopMenu::~ShopMenu() {
    if (items) {
        delete[] items;
        items = NULL;
    }
}
#endif
