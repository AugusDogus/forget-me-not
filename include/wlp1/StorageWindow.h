#ifndef WLP1_STORAGE_WINDOW_H
#define WLP1_STORAGE_WINDOW_H

#include "game/ConsoleMenu.h"
#include "game/ItemBox.h"
#include "game/MenuCounters.h"
#include "game/MenuIcon.h"
#include "game/MenuTab.h"
#include "game/NumberPicker.h"
#include "game/PlayerStatus.h"
#include "game/Rucksack.h"

struct SoundManager;
struct StorageWindow;
typedef StorageWindow StorageMenu;
typedef MenuIcon StorageIcon;
typedef NamedLabel StorageCaption;
typedef TemporaryMenuText StorageText;
typedef PlayerStatus StorageHand;
typedef BoxInterface StorageBox;
typedef Point StoragePoint;

struct StorageButton {
    typedef void (*Action)(StorageWindow*, StorageButton*);
    u8 id;
    ConsoleElement* icon;
    u8 up, down, left, right;
    Action confirm, cancel, buttonX, buttonY, buttonZ;
    Action prevPage, nextPage;
    void (*scroll)(StorageWindow*, s32, StorageButton*);
    void (*onFocus)(StorageWindow*, ConsoleElement*, bool);
    u8 type;
    u16 key, value;
};

struct StoragePanel {
    StoragePanel()
        : left(1, NULL, 0, 0, 0, NULL), right(1, NULL, 0, 0, 0, NULL), caption(3),
          group(Rucksack::NoPage), alternateGroup(Rucksack::NoPage), page(0) {}

    MenuIcon icons[10];
    IconElement left, right;
    PairLabel caption;
    s32 group, alternateGroup;
    u32 page;
};

struct StorageTransfer {
    enum { ToStorage = 1, ToRucksack = 2 };
    s32 item, direction, quantity, position;
};

struct StorageSelection {
    enum Source { None, Hand, Bag, Box };
    Source source;
    s32 position;
};

struct StorageResult {
    s32 current, next, status;
    s32 args[3];
};

enum StorageNotice { WrongGroup = 0x01000000, StackFull = 0x01000001, NoSpace = 0x01000002 };

// The storage pages share their task, widgets and dialog state. All views need
// one native layout, including the virtual base offsets of the derived pages.
struct StorageWindow : Task, virtual MenuDialog {
    StorageWindow();
    virtual ~StorageWindow();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual void Initialize(Agc*) = 0;
    virtual void HandleControls(u32 repeat, u32 pressed);
    virtual void UpdateAnimations();
    virtual void Register() = 0;
    virtual void UpdatePageArrows(u32 repeat, u32 pressed);
    virtual void InitializeBag(Agc*);
    virtual void InitializeBox(Agc*);
    virtual void PositionIcons(StorageIcon*, StoragePoint*, StoragePoint*);
    virtual s32 BagCapacity();
    virtual u32 BagPages();
    virtual void RefreshPanels();
    virtual void UpdatePages();
    virtual void UpdateHand();
    virtual void UpdateArrows();
    virtual void UpdateNumbers();
    virtual void Highlight();
    virtual void Select(u32 id);
    virtual void UpdateCaption();
    virtual bool OnHand();
    virtual bool OnBag();
    virtual bool OnBox();
    virtual bool OnTab();
    virtual bool LocateSelection(bool message);
    virtual u8 SelectItem(s32 item);
    virtual bool Locate(s32 item, bool findSpace, bool message);
    virtual bool ExchangeBag(s32 held, s32 item, s32 position);
    virtual bool ExchangeBox(s32 held, s32 item, s32 position);
    virtual void Reverse();
    virtual bool AcceptsGroup(s32 item, s32 group, s32 alternate);
    virtual bool SameItem(s32* bag, s32* box);
    virtual bool Transfer(StorageTransfer*);
    virtual bool ChooseQuantity(s32 bag, s32 box);
    virtual void ConfirmQuantity();
    virtual bool BeginSelection();
    virtual bool CompleteSelection();
    virtual void FadeIn();
    virtual s32 WaitFadeIn();
    virtual void BeginInput();
    virtual s32 UpdateInput();
    virtual void CloseMenu();
    virtual void FadeOut();
    virtual s32 WaitFadeOut();
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);
    virtual void Open(s32 id, s32 arg, s32 option, s32 position);
    virtual void Focus(ConsoleElement*, bool selected);
    virtual void PreviousPage();
    virtual void NextPage();
    virtual void Inspect();
    virtual void Confirm();
    virtual void CancelSelection();
    virtual void Switch(s32 direction);
    virtual void ChangeTab(s32 direction);
    virtual void Next();
    virtual void Previous();
    virtual s32 Label();
    virtual s32 Description();
    virtual bool Accepts(s32 item) = 0;
    virtual u32 Capacity() = 0;
    virtual u32 PageCount() = 0;

    void Load(Agc* agc);
    void RegisterControls();
    StorageButton* Find(u32 id);

    StorageButton buttons[25];
    StorageButton* selected;
    StorageButton* entries;
    u32 count;
    Rucksack* bag;
    BoxInterface* box;
    PlayerStatus* hand;
    SoundManager* sound;
    ConsoleItem background;
    NamedLabel caption;
    ConsoleItem left, right;
    MenuIcon held, preview;
    StoragePanel bagPanel, boxPanel;
    NumberPicker amount;
    s32 state;
    StorageTransfer transfer;
    StorageSelection selection;
    StorageResult result;
    bool finished;

    u32 BagPosition() const { return selected->id + bagPanel.page * 10; }
    u32 BoxPosition() const { return selected->id - 10 + boxPanel.page * 10; }
    void ShowCaption();
    void ShowCaption(const StorageText&);
    void HideCaption();
};

struct StorageTabs {
    virtual ~StorageTabs() {}
    StorageTabs(MenuTab* tabs, s32 count) : tabs(tabs), count(count), index(0) { Set(0); }
    void Set(s32 index);

    MenuTab* tabs;
    u32 count, index;
};

struct RefrigeratorPage : virtual StorageWindow {
    RefrigeratorPage();
    virtual ~RefrigeratorPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
};

struct FoodStockPage : virtual StorageWindow {
    FoodStockPage();
    virtual ~FoodStockPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
};

struct ShelfPage : virtual StorageWindow {
    ShelfPage();
    virtual ~ShelfPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual u8 SelectItem(s32 item);
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
    virtual s32 Label();
    virtual s32 Description();
    virtual void Switch(s32 direction);
    virtual void ChangeTab(s32 direction);
    void SetGroup(s32 index);

    MenuTab buttons[2];
    StorageTabs tabs;
};

struct DairyPage : virtual StorageWindow {
    DairyPage();
    virtual ~DairyPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
    virtual void Next();
    virtual void Previous();
    virtual s32 Label();
    virtual s32 Description();

    ConsoleItem first, second;
};

struct CropPage : virtual StorageWindow {
    CropPage();
    virtual ~CropPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual u8 SelectItem(s32 item);
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
    virtual void Switch(s32 direction);
    virtual void ChangeTab(s32 direction);
    virtual void Next();
    virtual void Previous();
    virtual s32 Label();
    virtual s32 Description();
    void SetGroup(s32 index);

    ConsoleItem first, second;
    MenuTab buttons[2];
    StorageTabs tabs;
};

#endif
