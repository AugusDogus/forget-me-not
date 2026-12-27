#ifndef GAME_RUCKSACK_MENU_H
#define GAME_RUCKSACK_MENU_H

#include "game/MenuAnchor.h"
#include "game/RucksackNavigation.h"

struct SlotWidget : MenuWidget {
    virtual void SetPosition(MenuPoint&);
    virtual void GetPosition(MenuPoint&);
    virtual void SetDepth(f32);
};

struct ItemIcon : SlotWidget {
    ItemIcon();
    explicit ItemIcon(f32);
    ~ItemIcon();
    void SetItem(s32 item);
    void SetQuantity(s32 count);

    u8 field08[0x1E8 - 8];
    s32 item;
    s32 actor;
    s32 count;
    u8 field1F4[0x250 - 0x1F4];
};

struct TabIcon : SlotWidget {
    TabIcon(s32, s32, s32, s32, s32, s32);
    ~TabIcon();
    u8 field08[0x172 - 8];
    bool pressed;
    u8 field173[0x1D];
};

struct PageLabel : SlotWidget {
    explicit PageLabel(s32 font);
    ~PageLabel();
    u8 field08[0x158 - 8];
};

struct RucksackCaption : SlotWidget {
    u8 field08[0x255 - 8];
    bool visible;
    u8 field256[0x284 - 0x256];
};

struct RucksackPreview : SlotWidget {
    u8 field08[0xC8 - 8];
    f32 size;
    u8 fieldCC[4];
};

struct RucksackPanel : SlotWidget {
    RucksackPanel(s32, s32, s32, s32, s32);
    virtual ~RucksackPanel();
    u8 field08[0x154 - 8];
};

struct RucksackTab : SlotWidget {
    RucksackTab();
    virtual ~RucksackTab();
    u8 field08[0x84 - 8];
};

struct TabSet {
    TabSet(RucksackTab* tabs, s32 count);
    virtual ~TabSet();

    RucksackTab* tabs;
    s32 count;
    s32 current;
};

extern "C" void SelectMenuTab(TabSet*, s32);

struct MessageRequest {
    s32 id;
    s32 item;
    s32 value;
    bool pending;
};

struct DialogState {
    s32 previous;
    s32 current;
    s32 mode;
};

struct RucksackDialog {
    virtual ~RucksackDialog();
    virtual void Request(s32 id, s32 item, s32 value) = 0;
    virtual void Cancel() = 0;
    virtual void Start() = 0;
    virtual bool Tick(u32 repeat, u32 pressed) = 0;
    virtual void Show(s32 id, s32 option, s32 state, s32 offset) = 0;
    virtual void Open(MessageRequest*) = 0;
    virtual void Close(s32*) = 0;

    DialogState state;
    MessageRequest request;
};

#ifdef AWL_HOST
#include "game/PlayerStatus.h"
#else
struct PlayerStatus {
    u8 fields[0x144];
    s32 item, carried;
};
#endif

struct SoundManager;
struct Rucksack;

enum MenuPhase { StartFadeIn, FadingIn, StartInput, Input, StartFadeOut, FadingOut, Closing };

struct MenuTransition {
    s32 current;
    s32 destination;
    s32 exitMode;
    s32 savedCursor;
    s32 field10;
    s32 field14;
};

// The button table starts at 0x50, after the task interfaces and the dialog pointer.
struct RucksackMenuData {
    RucksackButton slots[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 count;
    ItemIcon items[25];
    ItemIcon equipped;
    ItemIcon preview;
    RucksackPanel panel;
    RucksackCaption cursor;
    TabIcon left;
    TabIcon right;
    PageLabel pageLabel;
    u8 field4EC4[0x53AC - 0x4EC4];
    RucksackPreview model;
    Rucksack* bag;
    PlayerStatus* player;
    SoundManager* sound;
    MenuPhase phase;
    s32 group;
    u32 page;
    s32 source;
    bool closing;
    MenuTransition transition;
};

// Window variants share this callback table even when they supply their own widget types.
struct RucksackTaskView : VirtualSlots<0x10, 0x54> {
    u8 field14[0x4C - 0x14];
    RucksackDialog* dialog;

    virtual u8 TryPlayFatigueWarning() = 0;
    virtual s32 GetStaminaMotion() = 0;
    virtual u8 PlayStaminaMotion() = 0;
    virtual u32 Pages() = 0;
    virtual void UpdateItems() = 0;
    virtual void UpdatePageArrows() = 0;
    virtual void UpdatePageNumber() = 0;
    virtual void Select(s32 index) = 0;
    virtual void UpdateSelection() = 0;
    virtual void UpdatePreview() = 0;
    virtual void Exchange() = 0;
    virtual void FadeIn() = 0;
    virtual s32 WaitFadeIn() = 0;
    virtual void FadeOut() = 0;
    virtual u8 Finish() = 0;
    virtual void SetClosing() = 0;
    virtual void UpdateTabs(u32, u32) = 0;
    virtual void SelectTab() = 0;
    virtual void ScrollTabs(s32 direction) = 0;
    virtual void SelectItem() = 0;
    virtual void SelectHeldItem() = 0;
    virtual void CancelSelection() = 0;
    virtual void ShowHelp() = 0;
    virtual void PreviousPage() = 0;
    virtual void NextPage() = 0;
    virtual void Focus(void* icon, bool selected) = 0;
    virtual void OnClose() = 0;
    virtual void BuildSlots() = 0;
    virtual void UpdateWidgets() = 0;
    virtual void HandleInput(u32 repeat, u32 pressed) = 0;
    virtual void DrawWidgets() = 0;
    virtual u8 BeginSelection() = 0;
    virtual s32 UpdateSelectionInput() = 0;
    virtual void UpdateFocus() = 0;
};

struct RucksackMenuView : RucksackTaskView, RucksackMenuData {};

#endif
