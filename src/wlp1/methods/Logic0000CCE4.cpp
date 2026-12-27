#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Rucksack.h"
#include "game/Task.h"
#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/SoundPlayback.h"
#include "wlp1/StorageWindow.h"

extern const AgcKeys<25> frameKeys_Wlp1_01D0;

extern "C" {
extern u8 padCopyStatus[];
extern const StorageButton storageButtons[25];
extern const f32 cursorRate;
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void PositionMenuPageLabels(PairLabel*, const Point*, const Point*);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
}

static Point StoragePosition(Agc* agc, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_01D0.entries[index];
    const AgcFrameData* entry = agc->Frame(key.root, key.group, key.frame);
    Point point = {static_cast<f32>(entry->x), static_cast<f32>(entry->y)};
    return point;
}

static void LoadStorageItem(ConsoleItem& item, Agc* agc, u32 index, AgcFrame* frame, f32 depth) {
    const AgcKey& key = frameKeys_Wlp1_01D0.entries[index];
    ConfigureConsoleItem(&item, agc, key.root, key.group, key.frame, frame);
    item.SetDepth(depth);
}

extern "C" {
void LoadStorageWindow(StorageMenu* self, Agc* agc) {
    AgcFrame frame(agc);
    for (int i = 0; i < 25; ++i) {
        self->buttons[i] = storageButtons[i];
    }
    for (int i = 0; i < 10; ++i) {
        self->buttons[i].icon = &self->bagPanel.icons[i];
        self->buttons[i + 10].icon = &self->boxPanel.icons[i];
    }
    self->buttons[20].icon = &self->held;
    LoadStorageItem(self->background, agc, 0, NULL, 1000.0f);
    LoadStorageItem(self->left, agc, 15, &frame, 900.0f);
    LoadStorageItem(self->right, agc, 16, &frame, 900.0f);

    Point position = StoragePosition(agc, 5);
    self->held.SetPosition(&position);
    self->held.SetDepth(900.0f);
    self->held.showBackground = false;
    SetMenuIconSelected(&self->held, 1);

    SetMenuIconItem(&self->preview, NoItem);
    Point preview = {0.0f, 0.0f};
    self->preview.SetPosition(&preview);
    SetMenuIconRotation(&self->preview, -0.5235988f, 0.2617994f, 0.0f);
    self->preview.SetDepth(640.0f);
    self->preview.showBackground = false;
    SetMenuIconSpinning(&self->preview, true);
    self->InitializeBag(agc);
    self->InitializeBox(agc);

    position = StoragePosition(agc, 10);
    self->amount.SetPosition(&position);
    self->amount.SetDepth(900.0f);
    self->caption.SetDepth(660.0f);
    SetConsoleItemMovement(&self->caption, true, cursorRate);
    self->Select(0);
    self->UpdateCaption();
}

s32 UpdateStorageInput(StorageMenu* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    self->UpdatePageArrows(repeat, pressed);
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) {
        switch (self->amount.Update(repeat, pressed)) {
        case 3:
            self->ConfirmQuantity();
            break;
        case 4:
            self->RefreshPanels();
            break;
        case 0:
            self->HandleControls(repeat, pressed);
            break;
        }
    }
    self->UpdateNumbers();
    return 0;
}
#else
struct StorageIcon {
    u8 data[0x1E8];
    s32 item;
    s32 slot;
    u8 field1F0[0xA];
    u8 field1FA;
    u8 field1FB[0x55];
};

struct StorageMenu;

struct StorageButton {
    typedef void (*Action)(StorageMenu*, StorageButton*);
    u8 id;
    StorageIcon* icon;
    u8 up;
    u8 down;
    u8 left;
    u8 right;
    Action confirm;
    Action cancel;
    Action buttonX;
    Action buttonY;
    Action buttonZ;
    Action prevPage;
    Action nextPage;
    void (*scroll)(StorageMenu*, s32, StorageButton*);
    Action field2C;
    u8 field30;
    u16 field32;
    u16 field34;
};

struct StoragePanel {
    StorageIcon icons[10];
    u8 left[0x190];
    u8 right[0x190];
    u8 caption[0x158];
    s32 first;
    s32 last;
    s32 page;
};

struct StorageMenu {
    u8 prefix[0x50];
    StorageButton buttons[25];
    StorageButton* selected;
    StorageButton* entries;
    u32 entryCount;
    Rucksack* rucksack;
    s32 field5D8;
    void* storage;
    u8* audio;
    u8 background[0x154];
    u8 cursor[0x284];
    u8 left[0x154];
    u8 right[0x154];
    StorageIcon active;
    StorageIcon preview;
    StoragePanel first;
    StoragePanel second;
    u8 control[0x570];
    u8 field4DBC[0x14];
    s32 mode;

    u8 OnFirstPanel() {
        return reinterpret_cast<Method0<0x10, 0xA0, u8>*>(this)->Invoke();
    }

    u8 OnSecondPanel() {
        return reinterpret_cast<Method0<0x10, 0xA4, u8>*>(this)->Invoke();
    }

    void Select(u32 index) {
        reinterpret_cast<Method1<0x10, 0x94, void, u32>*>(this)->Invoke(index);
    }

    void Refresh() {
        reinterpret_cast<Method0<0x10, 0x98, void>*>(this)->Invoke();
    }
};

struct StoragePoint {
    f32 x;
    f32 y;
};

typedef Method1<4, 0x18, void, TaskManager*> StorageDraw;

extern "C" {
extern u8 padCopyStatus[];
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void SetMenuIconItem(void*, s32);
s32 HandleNumberPickerInput(void*, u32, u32);
s32 PlaySoundEffect(u8*, s32, s32);
}

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern const AgcKeys<25> frameKeys_Wlp1_01D0;
void SelectFrame_Wlp1_10DA4(AgcFrameSlot*, u32);

// The local storage resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct StorageFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    StorageFrame(Agc* agc)
        : table(consoleAgcNodeVtable), resource(agc), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~StorageFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, StoragePoint& point) {
        SelectFrame_Wlp1_10DA4(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, StoragePoint*> SetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

extern "C" {
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void PositionMenuPageLabels(void*, StoragePoint*, StoragePoint*);
void SetMenuIconRotation(void*, f32, f32, f32);
void SetMenuIconSpinning(void*, s32);
void SetMenuIconSelected(void*, s32);
void SetConsoleItemMovement(void*, u8, f32);
extern const StorageButton lbl_2_rodata_21C[25];
extern const f32 lbl_2_rodata_7B8[1];
}

static inline StorageButton* FindButton(StorageMenu* self, u8 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (self->entries[i].id == id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

extern "C" {
void LoadStorageWindow(StorageMenu* self, Agc* agc) {
    StorageFrame frame(agc);
    StoragePoint position;
    for (int i = 0; i < 25; ++i) {
        self->buttons[i] = lbl_2_rodata_21C[i];
    }
    StorageButton* button = FindButton(self, 0);
    for (int i = 0; i < 10; ++i) {
        button->icon = &self->first.icons[i];
        ++button;
    }
    for (int i = 0; i < 10; ++i) {
        button->icon = &self->second.icons[i];
        ++button;
    }
    FindButton(self, 20)->icon = &self->active;
    ConfigureConsoleItem(self->background, agc, frameKeys_Wlp1_01D0.entries[0].root,
                frameKeys_Wlp1_01D0.entries[0].group, frameKeys_Wlp1_01D0.entries[0].frame, NULL);
    reinterpret_cast<SetDepth*>(self->background)->Invoke(1000.0f);
    ConfigureConsoleItem(self->left, agc, frameKeys_Wlp1_01D0.entries[15].root,
                frameKeys_Wlp1_01D0.entries[15].group, frameKeys_Wlp1_01D0.entries[15].frame,
                reinterpret_cast<AgcFrameSlot*>(&frame));
    reinterpret_cast<SetDepth*>(self->left)->Invoke(900.0f);
    ConfigureConsoleItem(self->right, agc, frameKeys_Wlp1_01D0.entries[16].root,
                frameKeys_Wlp1_01D0.entries[16].group, frameKeys_Wlp1_01D0.entries[16].frame,
                reinterpret_cast<AgcFrameSlot*>(&frame));
    reinterpret_cast<SetDepth*>(self->right)->Invoke(900.0f);

    frame.Position(5, position);
    reinterpret_cast<SetPosition*>(&self->active)->Invoke(&position);
    reinterpret_cast<SetDepth*>(&self->active)->Invoke(900.0f);
    self->active.field1FA = 0;
    SetMenuIconSelected(&self->active, 1);

    SetMenuIconItem(&self->preview, 0);
    StoragePoint preview = {0.0f, 0.0f};
    reinterpret_cast<SetPosition*>(&self->preview)->Invoke(&preview);
    SetMenuIconRotation(&self->preview, -0.5235988f, 0.2617994f, 0.0f);
    reinterpret_cast<SetDepth*>(&self->preview)->Invoke(640.0f);
    self->preview.field1FA = 0;
    SetMenuIconSpinning(&self->preview, 1);
    reinterpret_cast<Method1<0x10, 0x68, void, Agc*>*>(self)->Invoke(agc);
    reinterpret_cast<Method1<0x10, 0x6C, void, Agc*>*>(self)->Invoke(agc);

    frame.Position(10, position);
    reinterpret_cast<SetPosition*>(self->control)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->control)->Invoke(900.0f);
    reinterpret_cast<SetDepth*>(self->cursor)->Invoke(660.0f);
    SetConsoleItemMovement(self->cursor, 1, lbl_2_rodata_7B8[0]);
    self->Select(0);
    self->Refresh();
}

s32 UpdateStorageInput(StorageMenu* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    reinterpret_cast<Method2<0x10, 0x64, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    Field<Method0<0, 0x14, void>*>(self, 0x4C)->Invoke();
    if (!Field<Method2<0, 0x18, u8, u32, u32>*>(self, 0x4C)->Invoke(repeat, pressed)) {
        switch (HandleNumberPickerInput(self->control, repeat, pressed)) {
        case 3:
            reinterpret_cast<Method0<0x10, 0xD4, void>*>(self)->Invoke();
            break;
        case 4:
            reinterpret_cast<Method0<0x10, 0x7C, void>*>(self)->Invoke();
            break;
        case 0:
            reinterpret_cast<Method2<0x10, 0x58, void, u32, u32>*>(self)->Invoke(repeat, pressed);
            break;
        }
    }
    reinterpret_cast<Method0<0x10, 0x8C, void>*>(self)->Invoke();
    return 0;
}
#endif

void HandleStorageInput(StorageMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];

    if (pressed & 0x1000) {
#ifdef AWL_HOST
        PlaySoundEffect(self->sound, 3, NULL);
        self->CloseMenu();
    } else if (pressed & 0x10) {
        self->selected->buttonZ(self, self->selected);
        self->Previous();
#else
        PlaySoundEffect(self->audio, 3, 0);
        reinterpret_cast<Method0<0x10, 0xF0, void>*>(self)->Invoke();
    } else if (pressed & 0x10) {
        self->selected->buttonZ(self, self->selected);
        reinterpret_cast<Method0<0x10, 0x12C, void>*>(self)->Invoke();
#endif
    } else if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x200) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x400) {
        self->selected->buttonX(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
#ifdef AWL_HOST
        PlaySoundEffect(self->sound, 7, NULL);
#else
        PlaySoundEffect(self->audio, 7, 0);
#endif
        self->selected->prevPage(self, self->selected);
        self->Select(self->selected->id);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
#ifdef AWL_HOST
        PlaySoundEffect(self->sound, 7, NULL);
#else
        PlaySoundEffect(self->audio, 7, 0);
#endif
        self->selected->nextPage(self, self->selected);
        self->Select(self->selected->id);
    } else if (repeat & 0x400000) {
        self->selected->scroll(self, 2, self->selected);
    } else if (repeat & 0x800000) {
        self->selected->scroll(self, 3, self->selected);
    } else {
        StorageButton* button = self->selected;
        u32 index;
        do {
            if ((repeat & 0x10000) || (repeat & 8)) {
                index = button->up;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                index = button->down;
            } else if ((repeat & 0x40000) || (repeat & 1)) {
                index = button->left;
            } else if ((repeat & 0x80000) || (repeat & 2)) {
                index = button->right;
            } else {
                return;
            }
#ifdef AWL_HOST
            if (index >= self->count) {
                return;
            }
#endif
            button = &self->buttons[index];
        } while (button->icon == NULL);
#ifdef AWL_HOST
        bool wasBag = self->OnBag();
        bool wasBox = self->OnBox();
        bool wasOther = self->OnHand() || self->OnTab();
        self->Select(index);
        StorageSelection::Source source = self->selection.source;
        if (source != StorageSelection::None) {
            if (wasBag && self->OnBox()) {
                self->LocateSelection(source != StorageSelection::Box);
            } else if (wasBox && self->OnBag()) {
                self->LocateSelection(source != StorageSelection::Bag);
            } else if (wasOther && (self->OnBag() || self->OnBox())) {
                self->LocateSelection(true);
            }
        }
        self->UpdateCaption();
        PlaySoundEffect(self->sound, 1, NULL);
#else
        if (index != 26) {
            u8 wasFirst = self->OnFirstPanel();
            u8 wasSecond = self->OnSecondPanel();
            u8 wasActive = reinterpret_cast<Method0<0x10, 0x9C, u8>*>(self)->Invoke();
            u8 wasOther = reinterpret_cast<Method0<0x10, 0xA8, u8>*>(self)->Invoke();
            u8 refresh = 0;
            u8 enable = 1;
            self->Select(index);
            if (self->mode != 0) {
                if (wasFirst && self->OnSecondPanel()) {
                    refresh = 1;
                    if (self->mode == 3)
                        enable = 0;
                }
                if (wasSecond && self->OnFirstPanel()) {
                    refresh = 1;
                    if (self->mode == 2)
                        enable = 0;
                }
                if (wasActive && (self->OnFirstPanel() || self->OnSecondPanel())) {
                    refresh = 1;
                    enable = 1;
                }
                if (wasOther && (self->OnFirstPanel() || self->OnSecondPanel())) {
                    refresh = 1;
                    enable = 1;
                }
                if (refresh) {
                    reinterpret_cast<Method1<0x10, 0xAC, void, u8>*>(self)->Invoke(enable);
                }
            }
            self->Refresh();
            PlaySoundEffect(self->audio, 1, 0);
        }
#endif
    }
}

#ifdef AWL_HOST
static void DrawPanel(StoragePanel& panel, TaskManager* scheduler) {
    for (int i = 0; i < 10; ++i) {
        panel.icons[i].Register(scheduler);
    }
    panel.left.Register(scheduler);
    panel.right.Register(scheduler);
    panel.caption.Register(scheduler);
}

void RegisterStorageControls(StorageMenu* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    self->caption.Register(scheduler);
    self->amount.Register(scheduler);
    self->left.Register(scheduler);
    self->right.Register(scheduler);
    if (self->preview.item != NoItem || self->preview.actor != -1) {
        self->preview.Register(scheduler);
    }
    DrawPanel(self->bagPanel, scheduler);
    DrawPanel(self->boxPanel, scheduler);
    self->held.Register(scheduler);
    self->background.Register(scheduler);
}

void UpdateStorageArrowPresses(StorageMenu* self, u32 repeat, u32 pressed) {
    StoragePanel* panel;
    if (self->OnBag()) {
        panel = &self->bagPanel;
    } else if (self->OnBox()) {
        panel = &self->boxPanel;
    } else {
        return;
    }
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    panel->left.steady = (pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91);
    panel->right.steady = !panel->left.steady &&
                          ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91));
}

static void SetupArrow(IconElement& arrow, Agc* agc, u32 image, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_01D0.entries[image];
    ConfigureIconElement(&arrow, agc, key.root, key.group, key.frame, NULL);
    Point position = StoragePosition(agc, index);
    arrow.SetPosition(&position);
    arrow.SetDepth(900.0f);
}

static void InitializeStoragePanel(StorageMenu* self, StoragePanel& panel, Agc* agc,
                                   u32 cells, u32 arrows, u32 labels) {
    for (int i = 0; i < 10; ++i) {
        SetMenuIconItem(&panel.icons[i], NoItem);
        panel.icons[i].showBackground = false;
    }
    Point begin = StoragePosition(agc, cells);
    Point end = StoragePosition(agc, cells + 1);
    self->PositionIcons(panel.icons, &begin, &end);
    SetupArrow(panel.left, agc, 17, arrows);
    SetupArrow(panel.right, agc, 18, arrows + 1);
    begin = StoragePosition(agc, labels);
    end = StoragePosition(agc, labels + 1);
    PositionMenuPageLabels(&panel.caption, &begin, &end);
    panel.caption.SetDepth(900.0f);
}

void InitializeStorageBagPanel(StorageMenu* self, Agc* agc) {
    InitializeStoragePanel(self, self->bagPanel, agc, 1, 6, 11);
}

void InitializeStorageBoxPanel(StorageMenu* self, Agc* agc) {
    InitializeStoragePanel(self, self->boxPanel, agc, 3, 8, 13);
}
#else
static inline void DrawPanel(StoragePanel* panel, TaskManager* scheduler) {
    for (int i = 0; i < 10; ++i) {
        reinterpret_cast<StorageDraw*>(&panel->icons[i])->Invoke(scheduler);
    }
    reinterpret_cast<StorageDraw*>(panel->left)->Invoke(scheduler);
    reinterpret_cast<StorageDraw*>(panel->right)->Invoke(scheduler);
    reinterpret_cast<StorageDraw*>(panel->caption)->Invoke(scheduler);
}

void RegisterStorageControls(StorageMenu* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    reinterpret_cast<StorageDraw*>(self->cursor)->Invoke(scheduler);
    reinterpret_cast<StorageDraw*>(self->control)->Invoke(scheduler);
    reinterpret_cast<StorageDraw*>(self->left)->Invoke(scheduler);
    reinterpret_cast<StorageDraw*>(self->right)->Invoke(scheduler);
    u8 empty = self->preview.item == NoItem && self->preview.slot == -1;
    if (!empty) {
        reinterpret_cast<StorageDraw*>(&self->preview)->Invoke(scheduler);
    }
    DrawPanel(&self->first, scheduler);
    DrawPanel(&self->second, scheduler);
    reinterpret_cast<StorageDraw*>(&self->active)->Invoke(scheduler);
    reinterpret_cast<StorageDraw*>(self->background)->Invoke(scheduler);
}

void UpdateStorageArrowPresses(StorageMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    StoragePanel* panel;
    if (self->OnFirstPanel()) {
        panel = &self->first;
    } else if (self->OnSecondPanel()) {
        panel = &self->second;
    } else {
        return;
    }
    if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        panel->left[0x172] = 1;
        panel->right[0x172] = 0;
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        panel->left[0x172] = 0;
        panel->right[0x172] = 1;
    } else {
        panel->left[0x172] = 0;
        panel->right[0x172] = 0;
    }
}

static inline void SetupArrow(void* arrow, StorageFrame& frame, Agc* agc, u32 key, u32 index,
                              StoragePoint& position) {
    ConfigureIconElement(arrow, agc, frameKeys_Wlp1_01D0.entries[key].root,
                frameKeys_Wlp1_01D0.entries[key].group, frameKeys_Wlp1_01D0.entries[key].frame,
                NULL);
    frame.Position(index, position);
    reinterpret_cast<SetPosition*>(arrow)->Invoke(&position);
    reinterpret_cast<SetDepth*>(arrow)->Invoke(900.0f);
}

void InitializeStorageBagPanel(StorageMenu* self, Agc* agc) {
    StorageFrame frame(agc);
    StoragePoint begin, end, position;
    for (int i = 0; i < 10; ++i) {
        SetMenuIconItem(&self->first.icons[i], 0);
        self->first.icons[i].field1FA = 0;
    }
    frame.Position(1, begin);
    frame.Position(2, end);
    reinterpret_cast<Method3<0x10, 0x70, void, StoragePanel*, StoragePoint*, StoragePoint*>*>(self)
        ->Invoke(&self->first, &begin, &end);
    SetupArrow(self->first.left, frame, agc, 17, 6, position);
    SetupArrow(self->first.right, frame, agc, 18, 7, position);
    frame.Position(11, begin);
    frame.Position(12, end);
    PositionMenuPageLabels(self->first.caption, &begin, &end);
    reinterpret_cast<SetDepth*>(self->first.caption)->Invoke(900.0f);
}

void InitializeStorageBoxPanel(StorageMenu* self, Agc* agc) {
    StorageFrame frame(agc);
    StoragePoint begin, end, position;
    for (int i = 0; i < 10; ++i) {
        SetMenuIconItem(&self->second.icons[i], 0);
        self->second.icons[i].field1FA = 0;
    }
    frame.Position(3, begin);
    frame.Position(4, end);
    reinterpret_cast<Method3<0x10, 0x70, void, StoragePanel*, StoragePoint*, StoragePoint*>*>(self)
        ->Invoke(&self->second, &begin, &end);
    SetupArrow(self->second.left, frame, agc, 17, 8, position);
    SetupArrow(self->second.right, frame, agc, 18, 9, position);
    frame.Position(13, begin);
    frame.Position(14, end);
    PositionMenuPageLabels(self->second.caption, &begin, &end);
    reinterpret_cast<SetDepth*>(self->second.caption)->Invoke(900.0f);
}
#endif
}
