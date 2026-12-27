#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameSelection.h"
#include "game/Rucksack.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/DialoguePrompt.h"
#include "game/MessagePlayer.h"
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "wlp1/StorageWindow.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern Agc lbl_2_bss_D4;
extern Agc lbl_2_bss_FC;
extern Agc storeShelfGraphics;
extern Agc lbl_2_bss_14C;
extern Agc lbl_2_bss_174;
}

#ifndef AWL_HOST
struct StorageRequest {
    s32 id, item;
};

struct StorageDialog {
    StorageDialog();
    virtual ~StorageDialog();
    virtual void Post(s32 id, s32 item, s32 option);
    virtual void Update();
    virtual void Cancel();
    virtual void Reset();
    virtual void Open(s32 id, s32 arg, s32 option, s32 position);
    virtual void Show(StorageRequest*);
    virtual void Hide(StorageRequest*);

    u8 fields[8];
    s32 option;
    u8 tail[0x10];
};

struct StorageInventory {
    virtual ~StorageInventory();
};

struct SavedInventory : virtual StorageInventory {};

struct StorageEntry {
    u8 id;
    void* control;
    u8 fields[0x28];
    u8 type;
    u8 field31[3];
    u16 state;
    u8 tail[2];
};

struct StoragePoint;
struct StorageIcon;
struct StorageTransfer;

struct StorageWindow : Task, virtual StorageDialog {
    // The virtual dialog base precedes this window in derived page objects.
    StorageWindow();
    virtual ~StorageWindow();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual void Initialize(Agc*);
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void UpdateAnimations();
    virtual void Register();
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
    virtual void Close();
    virtual void FadeOut();
    virtual s32 WaitFadeOut();
    virtual void Show(StorageRequest*);
    virtual void Hide(StorageRequest*);
    virtual void Open(s32 id, s32 arg, s32 option, s32 position);
    virtual void Focus(StorageIcon*, bool selected);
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
    StorageEntry* FindEntry(u32 id);

    StorageEntry controls[25];
    StorageEntry* selected;
    StorageEntry* entries;
    u32 count;
    Rucksack* rucksack;
    StorageInventory* inventory;
    void* storage;
    u8* sound;
    u8 field5E4[0x974 - 0x5E4];
    s32 item;
    u8 field978[0xEB4 - 0x978];
    u8 icon[0x250];
    u8 field1104[0x2C9C - 0x1104];
    s32 group, otherGroup, page;
    u8 field2CA8[0x4834 - 0x2CA8];
    s32 mode;
    u8 field4838[8];
    s32 secondGroup, secondOtherGroup, secondPage;
    u8 field484C[0x4DD0 - 0x484C];
    s32 locked;
    u8 tail[0x4DF4 - 0x4DD4];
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
#endif

RefrigeratorPage::RefrigeratorPage() {
#ifdef AWL_HOST
    box = &gSaveGame->refrigerator;
    bagPanel.group = boxPanel.group = 1;
#else
    inventory = &Field<SavedInventory>(gSaveGame, 0x1480);
    group = 1;
    secondGroup = 1;
    page = 0;
    secondPage = 0;
#endif
    Load(&lbl_2_bss_D4);
    RefreshPanels();
}

RefrigeratorPage::~RefrigeratorPage() {}

#ifndef AWL_HOST
struct FoodStockPage : virtual StorageWindow {
    FoodStockPage();
    virtual ~FoodStockPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
};
#endif

FoodStockPage::FoodStockPage() {
#ifdef AWL_HOST
    box = &gSaveGame->foodStock;
    bagPanel.group = boxPanel.group = 1;
#else
    inventory = &Field<SavedInventory>(gSaveGame, 0x14A8);
    group = 1;
    secondGroup = 1;
    page = 0;
    secondPage = 0;
#endif
    Load(&lbl_2_bss_FC);
    RefreshPanels();
}

FoodStockPage::~FoodStockPage() {}

#ifndef AWL_HOST
struct StorageWidget : VirtualPrefix<4> {
    virtual void SetPosition(const void*);
    virtual void ReservedC();
    virtual void SetDepth(f32);
    virtual void Reserved14();
    virtual void Register(TaskManager*);
};

struct StoragePageTab : StorageWidget {
    StoragePageTab();
    ~StoragePageTab();
    u8 tabData[0x84 - 8];
};

struct StorageSprite : StorageWidget {
    StorageSprite(s32 = 0, s32 = 0, s32 = 0, s32 = 0, s32 = 0);
    ~StorageSprite();
    u8 spriteData[0x154 - 8];
};

struct StorageTabs {
    virtual ~StorageTabs() {}

    StorageTabs(StoragePageTab* tabs, s32 count) : tabs(tabs), count(count), index(0) {
        Set(index);
    }

    void Set(s32 index);

    StoragePageTab* tabs;
    s32 count;
    s32 index;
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

    StoragePageTab buttons[2];
    StorageTabs tabs;
};
#endif

ShelfPage::ShelfPage() : tabs(buttons, 2) {
#ifdef AWL_HOST
    box = &gSaveGame->shelf;
    bagPanel.group = boxPanel.group = 2;
    bagPanel.alternateGroup = boxPanel.alternateGroup = 6;
    boxPanel.caption.digits = 3;
#else
    inventory = &Field<SavedInventory>(gSaveGame, 0x14D0);
    group = 2;
    otherGroup = 6;
    secondGroup = 2;
    secondOtherGroup = 6;
    page = 0;
    secondPage = 0;
    mode = 3;
#endif
    Initialize(&storeShelfGraphics);
    RefreshPanels();
}

ShelfPage::~ShelfPage() {}

#ifndef AWL_HOST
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

    StorageSprite first, second;
};
#endif

DairyPage::DairyPage() {
#ifdef AWL_HOST
    box = &gSaveGame->productStorage;
    bagPanel.group = boxPanel.group = 4;
#else
    inventory = &Field<SavedInventory>(gSaveGame, 0x1119C);
    group = 4;
    secondGroup = 4;
    page = 0;
    secondPage = 0;
#endif
    Initialize(&lbl_2_bss_14C);
    RefreshPanels();
}

DairyPage::~DairyPage() {}

#ifndef AWL_HOST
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

    StorageSprite first, second;
    StoragePageTab buttons[2];
    StorageTabs tabs;
};
#endif

CropPage::CropPage() : tabs(buttons, 2) {
#ifdef AWL_HOST
    box = &gSaveGame->cropStorage;
    bagPanel.group = 3;
    boxPanel.group = 2;
    boxPanel.alternateGroup = 3;
#else
    inventory = &Field<SavedInventory>(gSaveGame, 0x111BC);
    group = 3;
    secondGroup = 2;
    secondOtherGroup = 3;
    page = 0;
    secondPage = 0;
#endif
    Initialize(&lbl_2_bss_174);
    RefreshPanels();
}

CropPage::~CropPage() {}

#ifdef AWL_HOST
void RefrigeratorPage::Register() { RegisterControls(); }
void FoodStockPage::Register() { RegisterControls(); }

static void ChangeStoragePage(StorageWindow* menu, s32 page, s32 effect) {
    menu->result.next = page;
    menu->result.args[0] = 0;
    menu->state = 4;
    PlaySoundEffect(menu->sound, effect, NULL);
}

void DairyPage::Next() {
    ChangeStoragePage(this, selected->id == 23 ? 3 : 4, 3);
}

void DairyPage::Previous() {
    ChangeStoragePage(this, gSaveGame->eventFlags.completed.Test(0x135) ? 4 : 3, 5);
}

void CropPage::Next() {
    ChangeStoragePage(this, selected->id == 23 ? 3 : 5, 3);
}

void CropPage::Previous() {
    ChangeStoragePage(this, 3, 5);
}
#endif

void ShelfPage::Register() {
    TaskManager* manager = TaskManager::Instance();
    for (int i = 0; i < 2; ++i) {
        buttons[i].Register(manager);
    }
    RegisterControls();
}

void DairyPage::Register() {
    TaskManager* manager = TaskManager::Instance();
    first.Register(manager);
#ifdef AWL_HOST
    if (gSaveGame->eventFlags.completed.Test(0x135)) {
#else
    if (Field<PackedArray>(gSaveGame, 0x120A4).Get(0x135)) {
#endif
        second.Register(manager);
    }
    RegisterControls();
}

void CropPage::Register() {
    TaskManager* manager = TaskManager::Instance();
    for (int i = 0; i < 2; ++i) {
        buttons[i].Register(manager);
    }
    first.Register(manager);
    second.Register(manager);
    RegisterControls();
}

bool ShelfPage::Accepts(s32 item) {
    const ItemInfo* info = &itemTable[item];
    u8 flags = info->group;
    return (flags & 4) || (flags & 0x40);
}

bool CropPage::Accepts(s32 item) {
    const ItemInfo* info = &itemTable[item];
    u8 flags = info->group;
    return (flags & 8) || (flags & 4);
}

// As in the other storage pages, an unhandled selection preserves the receiver.
template <s32 first> inline s32 CropLabel(CropPage* self) {
    switch (self->selected->id) {
    case 23:
        return first;
    case 24:
        return first + 1;
    case 21:
        return first + 2;
    case 22:
        return first + 3;
    }
    return static_cast<s32>(reinterpret_cast<saddr>(self));
}

s32 CropPage::Label() {
    return CropLabel<0x147>(this);
}

s32 CropPage::Description() {
    return CropLabel<0xE5>(this);
}

inline s32 MatchGroup(const ItemInfo& info, s32 group) {
    s32 page = Rucksack::PageForGroup(group);
    u8 mask = 1 << page;
    return info.group & mask;
}

template <class Page> inline u8 SelectStorageItem(Page* self, s32 item) {
    if (item != 0) {
        const ItemInfo& info = itemTable[item];
#ifdef AWL_HOST
        if (self->bagPanel.group != 0 && !MatchGroup(info, self->bagPanel.group) &&
            self->bagPanel.alternateGroup != Rucksack::NoPage) {
            if (MatchGroup(info, self->bagPanel.alternateGroup)) {
#else
        if (self->group != 0 && !MatchGroup(info, self->group) &&
            self->otherGroup != Rucksack::NoPage) {
            if (MatchGroup(info, self->otherGroup)) {
#endif
                if (self->tabs.index == 0) {
                    self->tabs.Set(1);
                    self->SetGroup(1);
                } else {
                    self->tabs.Set(0);
                    self->SetGroup(0);
                }
            } else {
#ifdef AWL_HOST
                self->Queue(WrongGroup, item, 0);
#else
                self->Post(0x1000000, item, 0);
#endif
                return 0;
            }
        }
    }
    return 1;
}

u8 ShelfPage::SelectItem(s32 item) {
    return SelectStorageItem(this, item);
}

u8 CropPage::SelectItem(s32 item) {
    return SelectStorageItem(this, item);
}

#ifdef AWL_HOST
void ShelfPage::SetGroup(s32 index) {
    bagPanel.group = index == 0 ? 2 : 6;
    bagPanel.alternateGroup = index == 0 ? 6 : 2;
    bagPanel.page = 0;
}

void CropPage::SetGroup(s32 index) {
    bagPanel.group = index == 0 ? 3 : 2;
    bagPanel.page = 0;
}
#else
extern "C" s32 PlaySoundEffect(u8*, s32, s32);
#endif

void ShelfPage::ChangeTab(s32 direction) {
#ifdef AWL_HOST
    if (selection.source != StorageSelection::None) {
#else
    if (locked) {
#endif
        return;
    }
    if (direction == 2) {
        tabs.Set(tabs.index - 1);
    } else if (direction == 3) {
        tabs.Set(tabs.index + 1);
    } else {
        return;
    }
#ifdef AWL_HOST
    SetGroup(tabs.index);
#else
    if (tabs.index == 0) {
        group = 2;
        otherGroup = 6;
    } else {
        group = 6;
        otherGroup = 2;
    }
    page = 0;
#endif
    RefreshPanels();
    PlaySoundEffect(sound, 5, 0);
}

void CropPage::ChangeTab(s32 direction) {
#ifdef AWL_HOST
    if (selection.source != StorageSelection::None) {
#else
    if (locked) {
#endif
        return;
    }
    if (direction == 2) {
        tabs.Set(tabs.index - 1);
    } else if (direction == 3) {
        tabs.Set(tabs.index + 1);
    } else {
        return;
    }
#ifdef AWL_HOST
    SetGroup(tabs.index);
#else
    if (tabs.index == 0) {
        group = 3;
    } else {
        group = 2;
    }
    page = 0;
#endif
    RefreshPanels();
    PlaySoundEffect(sound, 5, 0);
}

#ifdef AWL_HOST
extern "C" {
extern ConversationWindow* gDialogTask;
void SetMenuIconSize(MenuIcon*, s32);
const u8* GetItemName(s32);
void SetDialogueString(void*, s32, const u8*);
s32 GetBaseToolId(s32);
void SetDialogueNumber(void*, s32, s32);
}

void StorageWindow::OnFinish(const s32& id) {
    if (id & 0x10000000) {
        SetMenuIconItem(&preview, 0);
        SetMenuIconSize(&preview, 0);
    }
    gDialogTask->dialog.kind = 0;
}
#else
extern "C" {
extern void* gDialogTask;
void SetMenuIconItem(void*, s32);
void SetMenuIconSize(void*, s32);
u32 GetItemName(s32);
void SetDialogueString(void*, s32, u32);
s32 GetBaseToolId(s32);
void SetDialogueNumber(void*, s32, s32);
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, void (*)(s32));
}

struct StorageSave {
    u8 fields[0x27E4C];
    s16 amounts[4];
};

inline StorageSave* CurrentStorageSave() {
    return static_cast<StorageSave*>(gSaveGame);
}

inline void* CurrentMessage() {
    return gDialogTask;
}
#endif
inline void OpenDialog(StorageWindow& window, s32 id, s32 position) {
    window.Open(id, 0, 0, position);
}

#ifdef AWL_HOST
void StorageWindow::OnStart(const MenuRequest& pending) {
    ConversationWindow* message = gDialogTask;
    s32 position = OnBox() ? -0xD0 : 0x70;
    if (pending.type & 0x10000000) {
        message->dialog.kind = 2;
        OpenDialog(*this, pending.type, position);
        SetMenuIconItem(&preview, pending.type & ~0x10000000);
        SetMenuIconSize(&preview, 3);
    }
    if (pending.type & 0x20000000) {
        message->dialog.kind = 2;
        OpenDialog(*this, pending.type, position);
    }
    if (pending.type & 0x1000000) {
        SetDialogueString(message, 0, GetItemName(pending.message));
        OpenDialog(*this, 4 + (pending.type - WrongGroup), position);
    }
}
#else
void StorageWindow::Show(StorageRequest* request) {
    void* message = CurrentMessage();
    s32 position = OnBox() ? -0xD0 : 0x70;
    if (request->id & 0x10000000) {
        Field<s32>(message, 0x58) = 2;
        OpenDialog(*this, request->id, position);
        SetMenuIconItem(icon, request->id & ~0x10000000);
        SetMenuIconSize(icon, 3);
    }
    if (request->id & 0x20000000) {
        Field<s32>(message, 0x58) = 2;
        OpenDialog(*this, request->id, position);
    }
    if (request->id & 0x1000000) {
        switch (request->id) {
        case 0x1000000:
            SetDialogueString(message, 0, GetItemName(request->item));
            OpenDialog(*this, 4, position);
            break;
        case 0x1000001:
            SetDialogueString(message, 0, GetItemName(request->item));
            OpenDialog(*this, 5, position);
            break;
        case 0x1000002:
            SetDialogueString(message, 0, GetItemName(request->item));
            OpenDialog(*this, 6, position);
            break;
        }
    }
}

#endif

inline s16 ValueForItem(s32 id) {
    s32 index = GetBaseToolId(id) - 0x4EC;
#ifdef AWL_HOST
    return gSaveGame->counts[index];
#else
    return CurrentStorageSave()->amounts[index];
#endif
}

void StorageWindow::Open(s32 id, s32 arg, s32 option, s32 position) {
#ifdef AWL_HOST
    ConversationWindow* message = gDialogTask;
#else
    void* message = CurrentMessage();
#endif
    s32 group = 0x29;
    if (id & 0x10000000) {
        id &= ~0x10000000;
        group = 0x3B;
        if ((s32)itemTable[id].category == 3) {
            SetDialogueNumber(message, 0, ValueForItem(id));
        }
    }
    if (id & 0x20000000) {
        id &= ~0x20000000;
    }
    TryOpenDialogueWindow(message, 1, group, id, -1, position, arg, NULL);
#ifdef AWL_HOST
    mode = option;
#else
    StorageDialog::option = option;
#endif
}

void StorageWindow::Inspect() {
#ifdef AWL_HOST
    if (selected->type != 1) {
        if (caption.item != 0) Queue(caption.item | 0x10000000, 0, 0);
    } else if (selected->key == 1) {
        Queue(Description() | 0x20000000, 0, 0);
    }
}
#else
    s32 current = item;
    if ((s32)selected->type != 1) {
        if (current != 0) {
            Post(current | 0x10000000, 0, 0);
        }
    } else if (selected->state == 1) {
        Post(Description() | 0x20000000, 0, 0);
    }
}
#endif
extern const Vec unitScaleVector;
extern const f32 lbl_2_rodata_7E0;
extern const f32 lbl_2_rodata_7F4;
extern const f32 lbl_2_rodata_804;
extern const AgcKeys<25> frameKeys_Wlp1_01D0;

// Storage sprites are initialized with a temporary frame at the origin.
struct StorageNode {
    virtual ~StorageNode() {}

    virtual void Draw() = 0;

    Agc* resource;
    Vec position, rotation, scale;
    s16 alphaOffset[4];

    void ResetAlpha();

    explicit StorageNode(Agc* agc) : resource(agc), position(origin), scale(unitScaleVector) {
        Vec initial = {0.0f, 0.0f, 0.0f};
        rotation.x = initial.x;
        rotation.y = initial.y;
        rotation.z = initial.z;
        ResetAlpha();
    }
};

struct StorageElement : StorageNode {
    explicit StorageElement(Agc* agc) : StorageNode(agc), entry(NULL) {}

    virtual ~StorageElement() {}

    AgcFrameData* entry;
};

struct StorageSpriteFrame : StorageElement {
    explicit StorageSpriteFrame(Agc* agc) : StorageElement(agc) {}

    virtual ~StorageSpriteFrame() {}

    void Draw();
};

#ifdef AWL_HOST
extern "C" void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);

static void LoadSprite(ConsoleItem* sprite, Agc* agc, const AgcKey& key, AgcFrame* frame) {
    ConfigureConsoleItem(sprite, agc, key.root, key.group, key.frame, frame);
}
#else
extern "C" {
void ConfigureConsoleItem(StorageSprite*, Agc*, u16, u16, u16, StorageSpriteFrame*);
void ConfigureMenuTab(StoragePageTab*, Agc*, u16, u16);
}

inline StorageEntry* StorageWindow::FindEntry(u32 id) {
    for (u32 i = 0; i < count; ++i) {
        if (id == entries[i].id) {
            return &entries[i];
        }
    }
    return NULL;
}

inline void LoadSprite(StorageSprite* sprite, Agc* agc, const AgcKey& key,
                       StorageSpriteFrame* frame) {
    u8 id = key.frame;
    ConfigureConsoleItem(sprite, agc, key.root, key.group, id, frame);
}

inline StorageEntry* FindTab(StorageWindow& window, u32 index) {
    return window.FindEntry(21 + index);
}
#endif
void ShelfPage::Initialize(Agc* agc) {
    Load(agc);
    for (int i = 0; i < 2; ++i) {
#ifdef AWL_HOST
        const AgcKey& key = frameKeys_Wlp1_01D0.entries[19 + 2 * i];
        buttons[i].Set(&storeShelfGraphics, key.root, key.group);
        buttons[i].SetDepth(lbl_2_rodata_7E0);
        Find(21 + i)->icon = &buttons[i];
#else
        ConfigureMenuTab(&buttons[i], &storeShelfGraphics, frameKeys_Wlp1_01D0.entries[19 + 2 * i].root,
                    frameKeys_Wlp1_01D0.entries[19 + 2 * i].group);
        buttons[i].SetDepth(lbl_2_rodata_7E0);
        FindTab(*this, i)->control = &buttons[i];
#endif
    }
}

void DairyPage::Initialize(Agc* agc) {
#ifdef AWL_HOST
    AgcFrame frame(agc);
#else
    StorageSpriteFrame frame(agc);
#endif
    Load(agc);
    LoadSprite(&first, agc, frameKeys_Wlp1_01D0.entries[23], &frame);
    first.SetDepth(lbl_2_rodata_7F4);
    LoadSprite(&second, agc, frameKeys_Wlp1_01D0.entries[24], &frame);
    second.SetDepth(lbl_2_rodata_7F4);
#ifdef AWL_HOST
    Find(23)->icon = &first;
#else
    FindEntry(23)->control = &first;
#endif
#ifdef AWL_HOST
    if (gSaveGame->eventFlags.completed.Test(0x135)) {
#else
    if (Field<PackedArray>(gSaveGame, 0x120A4).Get(0x135)) {
#endif
#ifdef AWL_HOST
        Find(24)->icon = &second;
#else
        FindEntry(24)->control = &second;
#endif
    }
}

void CropPage::Initialize(Agc* agc) {
#ifdef AWL_HOST
    AgcFrame frame(agc);
#else
    StorageSpriteFrame frame(agc);
#endif
    Load(agc);
    LoadSprite(&first, agc, frameKeys_Wlp1_01D0.entries[23], &frame);
    first.SetDepth(lbl_2_rodata_804);
    LoadSprite(&second, agc, frameKeys_Wlp1_01D0.entries[24], &frame);
    second.SetDepth(lbl_2_rodata_804);
#ifdef AWL_HOST
    Find(23)->icon = &first;
#else
    FindEntry(23)->control = &first;
#endif
#ifdef AWL_HOST
    Find(24)->icon = &second;
#else
    FindEntry(24)->control = &second;
#endif
    for (int i = 0; i < 2; ++i) {
#ifdef AWL_HOST
        const AgcKey& key = frameKeys_Wlp1_01D0.entries[19 + 2 * i];
        buttons[i].Set(agc, key.root, key.group);
        buttons[i].SetDepth(lbl_2_rodata_804);
        Find(21 + i)->icon = &buttons[i];
#else
        ConfigureMenuTab(&buttons[i], agc, frameKeys_Wlp1_01D0.entries[19 + 2 * i].root,
                    frameKeys_Wlp1_01D0.entries[19 + 2 * i].group);
        buttons[i].SetDepth(lbl_2_rodata_804);
        FindTab(*this, i)->control = &buttons[i];
#endif
    }
}
