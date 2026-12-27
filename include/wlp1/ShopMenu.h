#ifndef WLP1_SHOP_MENU_H
#define WLP1_SHOP_MENU_H

#include "game/Ledger.h"
#include "game/Spinner.h"
#include "wlp1/ShopRecords.h"
#include "wlp1/StorageWindow.h"

struct ShopMenu;

struct ShopButton {
    typedef void (*Action)(ShopMenu*);
    u8 id;
    ConsoleElement* widget;
    u8 up, down, left, right;
    Action confirm, cancel, buttonX, buttonY, buttonZ, previousPage, nextPage;
    void (*category)(ShopMenu*, s32);
    void (*focus)(ShopMenu*, ConsoleElement*, bool);
    u8 flags;
    u16 message, help;
};

// The ledger, the two shipping windows and the order form share one scene.
struct ShopMenu : Task, virtual MenuDialog {
    ShopMenu();
    virtual ~ShopMenu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32) { return 0; }
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);
    virtual void Open(s32, s32, s32, s32);
    virtual bool HandleInput(u32, u32);

    ShopButton* Find(u8 id) {
        for (u32 i = 0; i < ButtonCount; ++i) {
            if (entries[i].id == id) return &entries[i];
        }
        return NULL;
    }
    void CloseTo(s32 destination) {
        result.next = destination;
        result.args[0] = 0;
        state = 4;
    }

    enum { ButtonCount = 43 };
    ShopButton entries[ButtonCount];
    ShopButton* current;
    MenuTextBuffer names[4];
    ConsoleItem background, first, second, third;
    IconElement left, right;
    ConsoleItem frame, mask, highlight;
    MoneyCounter money, price, total;
    NamedLabel cursor;
    Spinner spinner;
    NumberPicker picker;
    ConsoleItem picture;
    MenuTextLabel yearLabel;
    CounterLabel seasonLabel;
    SplitLabel dayLabel;
    MenuIcon icons[32];
    MenuTab tabs[3];
    StorageTabs selector;
    Ledger* ledger;
    DailyStatement daily;
    PeriodStatement summary;
    SoundManager* audio;
    s32 state;
    Register::Record* records;
    s32 count, page;
    Register::Category category;
    s32 lastYear, lastSeason, lastDay, year, season, day;
    StorageResult result;
    bool finished;
};

extern "C" {
void RefreshRegisterPage(ShopMenu*);
void SelectRegisterButton(ShopMenu*, u32);
void UpdateRegisterPageArrows(ShopMenu*);
u8 HandleRegisterDateListInput(ShopMenu*, u32, u32);
u8 HandleRegisterDayInput(ShopMenu*, u32, u32);
void ChangeRegisterTab(ShopMenu*, s32);
void SelectRegisterTab(ShopMenu*);
void ShowPreviousRegisterPage(ShopMenu*);
void ShowNextRegisterPage(ShopMenu*);
}
#endif
