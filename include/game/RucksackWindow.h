#ifndef GAME_RUCKSACK_WINDOW_H
#define GAME_RUCKSACK_WINDOW_H

#include "game/ClockLabel.h"
#include "game/ConsoleMenu.h"
#include "game/IconElement.h"
#include "game/MenuCounters.h"
#include "game/MenuIcon.h"
#include "game/MenuTab.h"
#include "game/PlayerStatus.h"
#include "game/Rucksack.h"
#include "game/RucksackNavigation.h"
#include "game/RucksackScene.h"

struct SoundManager;
struct MessageRequest;

struct TabSet {
    TabSet(MenuTab* tabs, s32 count);
    virtual ~TabSet() {}

    MenuTab* tabs;
    s32 count, current;
};

extern "C" void SelectMenuTab(TabSet*, s32);

// All original views of the rucksack window share this layout on the host.
struct RucksackMenu : Task, virtual MenuDialog {
    RucksackMenu();
    virtual ~RucksackMenu();
    virtual s32 BeginUpdate(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);
    virtual void FinishRequest(const s32&, s32) {}
    virtual void FinishClear(const s32&) {}
    void Notify(MessageRequest*);
    void Show(s32, s32, s32, s32);

    u8 TryPlayFatigueWarning();
    s32 GetStaminaMotion();
    u8 PlayStaminaMotion();
    virtual u32 Pages();
    void UpdateItems();
    void UpdatePageArrows();
    void UpdatePageNumber();
    void Select(s32 index);
    void UpdateSelection();
    void UpdatePreview();
    void Exchange();
    void FadeIn();
    s32 WaitFadeIn();
    void FadeOut();
    u8 Finish();
    void UpdateTabs(u32, u32);
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    void ShowHelp();
    void PreviousPage();
    void NextPage();
    void Focus(void* icon, bool selected);
    virtual void OnClose() {}
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleControls(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();

    RucksackButton* Find(u8 index) {
        for (u32 i = 0; i < count; ++i) {
            if (entries[i].id == index) return &entries[i];
        }
        return NULL;
    }

    void Refresh() {
        UpdateItems();
        UpdatePageArrows();
        UpdateFocus();
        Select(selected->id);
        if (selected->icon) selected->focus(this, selected->icon, true);
    }

    RucksackButton slots[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 count;
    MenuIcon items[25], equipped, preview;
    ConsoleItem panel;
    NamedLabel cursor;
    IconElement left, right;
    PairLabel pageLabel;
    MoneyCounter money;
    ClockLabel clock;
    CounterLabel season;
    SplitLabel day;
    ModelPreview model;
    Rucksack* bag;
    PlayerStatus* player;
    SoundManager* sound;
    MenuPhase phase;
    s32 group;
    u32 page;
    s32 source;
    bool closing;
    MenuTransition transition;
    ConsoleItem control1, control2;
    MenuTab tabs[7];
    TabSet categories;
};

struct RucksackInventory : RucksackMenu {
    RucksackInventory();
};

#endif
