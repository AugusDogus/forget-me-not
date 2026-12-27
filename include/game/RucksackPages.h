#ifndef GAME_RUCKSACKPAGES_H
#define GAME_RUCKSACKPAGES_H

#include "game/RucksackNavigation.h"
#include "game/Task.h"
#ifdef AWL_WLP1
#include "game/MenuIcon.h"
#endif

namespace RucksackPages {
struct Request;

struct Dialog {
    Dialog();
    virtual ~Dialog();
    virtual void Queue(s32, s32, s32);
    virtual void Cancel();
    virtual void Start();
    virtual bool Tick(u32, u32);
    virtual void Show(s32, s32, s32, s32);
    virtual void Open(Request*) = 0;
    virtual void Close(s32*) = 0;
    u8 data[0x1C];
};

struct Menu : Task, virtual Dialog {
    Menu();
    virtual ~Menu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 UpdateMarker();
    virtual s32 GetMarker();
    virtual void ShowMarker();
    virtual u32 Pages();
    virtual void UpdateItems();
    virtual void UpdatePageArrows();
    virtual void UpdatePageNumber();
    virtual void Select(s32 index);
    virtual void UpdateSelection();
    virtual void UpdatePreview();
    virtual void Exchange();
    virtual void FadeIn();
    virtual s32 WaitFadeIn();
    virtual void FadeOut();
    virtual s32 Finish();
    virtual void SetClosing();
    virtual void UpdateTabs(u32, u32);
    virtual void SelectTab() = 0;
    virtual void ScrollTabs(s32 direction) = 0;
    virtual void SelectItem() = 0;
    virtual void SelectHeldItem() = 0;
    virtual void CancelSelection() = 0;
    virtual void ShowHelp();
    virtual void PreviousPage();
    virtual void NextPage();
    virtual void Focus(void* icon, bool selected);
    virtual void OnClose();
    virtual void BuildSlots() = 0;
    virtual void UpdateWidgets() = 0;
    virtual void HandleInput(u32 repeat, u32 pressed) = 0;
    virtual void DrawWidgets() = 0;
    virtual u8 BeginSelection() = 0;
    virtual s32 UpdateSelectionInput() = 0;
    virtual void UpdateFocus() = 0;
    virtual void Open(Request*);
    virtual void Close(s32*);
    virtual void Show(s32, s32, s32, s32);
#ifdef AWL_HOST
    virtual void FinishRequest(const s32* event, void* context) = 0;
    virtual void FinishClear(const s32* event) = 0;
#else
    virtual void FinishRequest(const s32* event, void* context);
    virtual void FinishClear(const s32* event);
#endif

    RucksackButton buttons[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 count;
    u8 fields[0x54B4 - 0x804];
};

struct Tab {
    Tab();
    ~Tab();
    u8 data[0x84];
};

struct TabGroup {
    TabGroup(Tab* tabs, s32 count) : tabs(tabs), count(count), index(0) { Set(index); }
    virtual ~TabGroup() {}
    void Set(s32 index);
    Tab* tabs;
    s32 count;
    s32 index;
};

struct Sprite {
    Sprite(s32 = 0, s32 = 0, s32 = 0, s32 = 0, s32 = 0);
    ~Sprite();
    u8 data[0x154];
};

struct Quantity {
    Quantity();
    ~Quantity();
    u8 data[0x570];
};

#ifdef AWL_WLP1
struct Label : MenuTextLabel {
    Label() : MenuTextLabel(0) {}
};
typedef MenuTextBuffer Text;
typedef MenuIcon Icon;
#else
struct Label {
    Label(const void* text = NULL);
    ~Label();
    u8 data[0x98];
};

struct Text {
    Text();
    ~Text();
    u8 data[12];
};

struct Icon {
    explicit Icon(f32 depth = 500.0f);
    ~Icon();
    u8 data[0x250];
};
#endif

struct Digsite : Menu {
    Digsite();
    virtual ~Digsite();
    virtual u32 Pages();
    virtual void UpdateItems();
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();
    virtual void FinishRequest(const s32* event, void* context);
    virtual void FinishClear(const s32* event);

    u8* digsite;
};

struct Storage : Menu {
    Storage();
    virtual ~Storage();
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();
    virtual void FinishRequest(const s32* event, void* context);
    virtual void FinishClear(const s32* event);

    Sprite background;
    Quantity quantity;
    Tab tabs[7];
    TabGroup group;
    s32 item, amount, position;
};

struct Inventory : Menu {
    Inventory();
    virtual ~Inventory();
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();
    virtual void FinishRequest(const s32* event, void* context);
    virtual void FinishClear(const s32* event);

    Tab tabs[7];
    TabGroup group;
};

struct Cooking : Menu {
    Cooking();
    virtual ~Cooking();
    virtual void OnClose();
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();
    virtual void FinishRequest(const s32* event, void* context);
    virtual void FinishClear(const s32* event);

    Label options[5];
    Text labels[5];
    Icon ingredients[3];
    s32 step;
    s32 ids[5];
    s32 index;
    s32 total;
    s32 category;
};

struct Breeding : Menu {
    Breeding();
    virtual ~Breeding();
    virtual void OnClose();
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();
    virtual void FinishRequest(const s32* event, void* context);
    virtual void FinishClear(const s32* event);

    Icon inputs[2];
    s32 step;
};
} // namespace RucksackPages

#endif
