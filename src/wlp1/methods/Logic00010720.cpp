#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameSelection.h"
#include "game/Rucksack.h"
#include "game/Task.h"
#include "game/Virtual.h"

extern "C" {
extern void* gSaveGame;
extern Agc lbl_2_bss_D4;
extern Agc lbl_2_bss_FC;
extern Agc storeShelfGraphics;
extern Agc lbl_2_bss_14C;
extern Agc lbl_2_bss_174;
}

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

RefrigeratorPage::RefrigeratorPage() {
    inventory = &Field<SavedInventory>(gSaveGame, 0x1480);
    group = 1;
    secondGroup = 1;
    page = 0;
    secondPage = 0;
    Load(&lbl_2_bss_D4);
    RefreshPanels();
}

RefrigeratorPage::~RefrigeratorPage() {}

struct FoodStockPage : virtual StorageWindow {
    FoodStockPage();
    virtual ~FoodStockPage();
    virtual void Initialize(Agc*);
    virtual void Register();
    virtual bool Accepts(s32 item);
    virtual u32 Capacity();
    virtual u32 PageCount();
};

FoodStockPage::FoodStockPage() {
    inventory = &Field<SavedInventory>(gSaveGame, 0x14A8);
    group = 1;
    secondGroup = 1;
    page = 0;
    secondPage = 0;
    Load(&lbl_2_bss_FC);
    RefreshPanels();
}

FoodStockPage::~FoodStockPage() {}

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

ShelfPage::ShelfPage() : tabs(buttons, 2) {
    inventory = &Field<SavedInventory>(gSaveGame, 0x14D0);
    group = 2;
    otherGroup = 6;
    secondGroup = 2;
    secondOtherGroup = 6;
    page = 0;
    secondPage = 0;
    mode = 3;
    Initialize(&storeShelfGraphics);
    RefreshPanels();
}

ShelfPage::~ShelfPage() {}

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

DairyPage::DairyPage() {
    inventory = &Field<SavedInventory>(gSaveGame, 0x1119C);
    group = 4;
    secondGroup = 4;
    page = 0;
    secondPage = 0;
    Initialize(&lbl_2_bss_14C);
    RefreshPanels();
}

DairyPage::~DairyPage() {}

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

CropPage::CropPage() : tabs(buttons, 2) {
    inventory = &Field<SavedInventory>(gSaveGame, 0x111BC);
    group = 3;
    secondGroup = 2;
    secondOtherGroup = 3;
    page = 0;
    secondPage = 0;
    Initialize(&lbl_2_bss_174);
    RefreshPanels();
}

CropPage::~CropPage() {}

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
    if (Field<PackedArray>(gSaveGame, 0x120A4).Get(0x135)) {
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
    return reinterpret_cast<s32>(self);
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
        if (self->group != 0 && !MatchGroup(info, self->group) &&
            self->otherGroup != Rucksack::NoPage) {
            if (MatchGroup(info, self->otherGroup)) {
                if (self->tabs.index == 0) {
                    self->tabs.Set(1);
                    self->SetGroup(1);
                } else {
                    self->tabs.Set(0);
                    self->SetGroup(0);
                }
            } else {
                self->Post(0x1000000, item, 0);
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

extern "C" s32 PlaySoundEffect(u8*, s32, s32);

void ShelfPage::ChangeTab(s32 direction) {
    if (locked) {
        return;
    }
    if (direction == 2) {
        tabs.Set(tabs.index - 1);
    } else if (direction == 3) {
        tabs.Set(tabs.index + 1);
    } else {
        return;
    }
    if (tabs.index == 0) {
        group = 2;
        otherGroup = 6;
    } else {
        group = 6;
        otherGroup = 2;
    }
    page = 0;
    RefreshPanels();
    PlaySoundEffect(sound, 5, 0);
}

void CropPage::ChangeTab(s32 direction) {
    if (locked) {
        return;
    }
    if (direction == 2) {
        tabs.Set(tabs.index - 1);
    } else if (direction == 3) {
        tabs.Set(tabs.index + 1);
    } else {
        return;
    }
    if (tabs.index == 0) {
        group = 3;
    } else {
        group = 2;
    }
    page = 0;
    RefreshPanels();
    PlaySoundEffect(sound, 5, 0);
}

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

inline void OpenDialog(StorageWindow& window, s32 id, s32 position) {
    window.Open(id, 0, 0, position);
}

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

inline s16 ValueForItem(s32 id) {
    s32 index = GetBaseToolId(id) - 0x4EC;
    return CurrentStorageSave()->amounts[index];
}

void StorageWindow::Open(s32 id, s32 arg, s32 option, s32 position) {
    void* message = CurrentMessage();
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
    StorageDialog::option = option;
}

void StorageWindow::Inspect() {
    s32 current = item;
    if ((s32)selected->type != 1) {
        if (current != 0) {
            Post(current | 0x10000000, 0, 0);
        }
    } else if (selected->state == 1) {
        Post(Description() | 0x20000000, 0, 0);
    }
}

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

void ShelfPage::Initialize(Agc* agc) {
    Load(agc);
    for (int i = 0; i < 2; ++i) {
        ConfigureMenuTab(&buttons[i], &storeShelfGraphics, frameKeys_Wlp1_01D0.entries[19 + 2 * i].root,
                    frameKeys_Wlp1_01D0.entries[19 + 2 * i].group);
        buttons[i].SetDepth(lbl_2_rodata_7E0);
        FindTab(*this, i)->control = &buttons[i];
    }
}

void DairyPage::Initialize(Agc* agc) {
    StorageSpriteFrame frame(agc);
    Load(agc);
    LoadSprite(&first, agc, frameKeys_Wlp1_01D0.entries[23], &frame);
    first.SetDepth(lbl_2_rodata_7F4);
    LoadSprite(&second, agc, frameKeys_Wlp1_01D0.entries[24], &frame);
    second.SetDepth(lbl_2_rodata_7F4);
    FindEntry(23)->control = &first;
    if (Field<PackedArray>(gSaveGame, 0x120A4).Get(0x135)) {
        FindEntry(24)->control = &second;
    }
}

void CropPage::Initialize(Agc* agc) {
    StorageSpriteFrame frame(agc);
    Load(agc);
    LoadSprite(&first, agc, frameKeys_Wlp1_01D0.entries[23], &frame);
    first.SetDepth(lbl_2_rodata_804);
    LoadSprite(&second, agc, frameKeys_Wlp1_01D0.entries[24], &frame);
    second.SetDepth(lbl_2_rodata_804);
    FindEntry(23)->control = &first;
    FindEntry(24)->control = &second;
    for (int i = 0; i < 2; ++i) {
        ConfigureMenuTab(&buttons[i], agc, frameKeys_Wlp1_01D0.entries[19 + 2 * i].root,
                    frameKeys_Wlp1_01D0.entries[19 + 2 * i].group);
        buttons[i].SetDepth(lbl_2_rodata_804);
        FindTab(*this, i)->control = &buttons[i];
    }
}
