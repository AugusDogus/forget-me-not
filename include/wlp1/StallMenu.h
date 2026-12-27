#ifndef WLP1_STALL_MENU_H
#define WLP1_STALL_MENU_H

#ifdef AWL_HOST
#include "game/AnimalCare.h"
#include "game/ConsoleItem.h"
#include "game/ConsoleMenu.h"

struct BarnMenu;
struct SoundManager;

struct BarnButton {
    typedef void (*Action)(BarnMenu*, BarnButton*);

    u8 id;
    ConsoleItem* sprite;
    u8 up, down, left, right;
    Action confirm, cancel, buttonX, buttonY, buttonZ, prevPage, nextPage;
    void (*scroll)(BarnMenu*, s32, BarnButton*);
    void (*setFocus)(BarnMenu*, ConsoleItem*, bool);
    u8 field30;
    u16 field32, field34;
};

struct BarnIcon {
    BarnIcon() : icon(NULL), marker(NULL), pending(false), visible(false) {}

    ConsoleItem icon, marker;
    bool pending, visible;
};

struct BarnMenu : Task, virtual MenuDialog {
    BarnMenu();
    virtual ~BarnMenu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32) { return 0; }
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    enum { StallCount = 8 };
    BarnButton buttons[StallCount];
    BarnButton* entries;
    u32 entryCount;
    BarnButton* selected;
    FeedBarn* barn;
    SoundManager* audio;
    ConsoleItem background, cursor, overlay;
    BarnIcon stalls[StallCount];
    s32 mode, animal;
    bool assigned;
    s32 action, next, field1B94, timer, field1B9C, field1BA0;
    bool finished;
};

extern "C" {
extern BarnButton lbl_2_data_2E88[BarnMenu::StallCount];
void InitializeStallMenuLayout(BarnMenu*);
s32 UpdateStallMenuInput(BarnMenu*);
void HandleStallMenuNavigation(BarnMenu*, u32 repeat, u32 pressed);
void QueueStallMenuDraw(BarnMenu*);
void SelectBarnStall(BarnMenu*, u32 id);
void OpenStallSelectionDialog(BarnMenu*);
}
#endif

#endif
