#include "game/CookingData.h"
#include "game/CookingSkill.h"
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Rucksack.h"
#include "game/RucksackNavigation.h"
#include "game/Task.h"
#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/MessagePlayer.h"
#include "game/SaveGame.h"
#include "wlp1/CookingMenu.h"

typedef MenuIcon CookingIcon;
typedef Point CookingPoint;

extern "C" {
extern ConversationWindow* gDialogTask;
extern const u32 labelBlue;
s32 RefreshCookingStep(CookingMenu*);
s32 HandleCookingCategoryInput(CookingMenu*, u32, u32);
s32 AdvanceCookingStep(CookingMenu*);
s32 RewindCookingStep(CookingMenu*);
MenuIcon* SetMenuIconOverlayVisible(MenuIcon*, bool);
bool IsDialogueWindowActive();
}
#else
struct CookingIcon {
    u8 data[0x1E8];
    s32 item;
    s32 slot;
    u8 field1F0[0xA];
    u8 field1FA;
    u8 field1FB[0x55];
};

struct CookingOption {
    u8 data[0x98];
};

struct CookingMenu {
    u8 prefix[0x50];
    RucksackButton slots[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 entryCount;
    CookingIcon inventory[25];
    u8 field41D4[0x4424 - 0x41D4];
    CookingIcon preview;
    u8 background[0x154];
    u8 cursor[0x154];
    u8 field491C[0x4A4C - 0x491C];
    u8 left[0x190];
    u8 right[0x190];
    u8 caption[0x547C - 0x4D6C];
    Rucksack* bag;
    CookingSkill* skill;
    u8* sound;
    s32 mode;
    s32 page;
    u8 field5490[0x10];
    s32 action;
    s32 choice;
    s32 previous;
    u8 field54AC[8];
    CookingOption options[5];
    u8 labels[5][12];
    CookingIcon ingredients[3];
    s32 step;
    s32 ids[5];
    s32 index;
    s32 total;
    s32 category;
};

struct CookingPoint {
    f32 x;
    f32 y;
};

typedef Method3<0, 0xC, s32, s32, s32, s32> MenuAction;
typedef Method1<4, 0x18, void, TaskManager*> DrawElement;

struct MenuPrompt : VirtualSlots<0x10, 0xE4> {
    virtual void Show(s32, s32, s32, void*) = 0;
};

extern "C" {
// The caller uses the sign-extended CookingData::Experience result as a full word.
s32 GetCookingExperience(const CookingData*);
extern const u32 labelWhite;
extern const u32 labelBlack;
extern const u32 lbl_8034BBA8;
extern void* gDialogTask;
extern u8* gSaveGame;
s32 RefreshCookingStep(void*);
s32 HandleCookingCategoryInput(void*, u32, u32);
s32 AdvanceCookingStep(void*);
s32 RewindCookingStep(void*);
void SetMenuLabelColors(void*, u32, u32);
void SetMenuIconItem(void*, s32);
void SetMenuIconOverlayVisible(void*, s32);
u8 IsDialogueWindowActive(void*);
s32 PlaySoundEffect(u8*, s32, s32);
}
#endif

extern "C" {
extern u8 padCopyStatus[];
void PositionCookingCategoryCursor(CookingMenu*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
}

static inline void ReturnIngredient(CookingMenu* self, s32 item) {
    if (item != 0 && (itemTable[item].flags & 0x10)) {
        self->bag->Change(item, 1);
    }
}

static inline void SelectSlot(CookingMenu* self, s32 active) {
    u8 index = self->selected->id;
#ifdef AWL_HOST
    self->Focus(&self->items[index], active != 0);
#else
    reinterpret_cast<Method2<0x10, 0xB8, void, CookingIcon*, s32>*>(self)->Invoke(
        &self->inventory[index], active);
#endif
}

static inline void CollectIngredients(CookingMenu* self, s32* items, bool restore) {
    for (int i = 0; i < 3; ++i) {
        items[i] = self->ingredients[i].item;
        if (restore) {
            ReturnIngredient(self, items[i]);
        }
    }
}

extern "C" {
s32 UpdateCookingSelectionInput(CookingMenu* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
#ifdef AWL_HOST
    if (self->step >= 1) {
        self->UpdateTabs(repeat, pressed);
    }
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed) && HandleCookingCategoryInput(self, repeat, pressed)) {
        self->HandleControls(repeat, pressed);
    }
#else
    if (self->step >= 1) {
        reinterpret_cast<Method2<0x10, 0x94, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    }
    Field<Method0<0, 0x14, void>*>(self, 0x4C)->Invoke();
    if (!Field<Method2<0, 0x18, u8, u32, u32>*>(self, 0x4C)->Invoke(repeat, pressed) &&
        static_cast<u8>(HandleCookingCategoryInput(self, repeat, pressed))) {
        reinterpret_cast<Method2<0x10, 0xC8, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    }
#endif
    return 0;
}

void HandleCookingMenuInput(CookingMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];

    if (pressed & 0x1000) {
        PlaySoundEffect(self->sound, 3, 0);
#ifdef AWL_HOST
        self->Queue(self->step > 1 ? 0 : 1, 0, 0);
#else
        if (self->step > 1) {
            Field<MenuAction*>(self, 0x4C)->Invoke(0, 0, 0);
        } else {
            Field<MenuAction*>(self, 0x4C)->Invoke(1, 0, 0);
        }
#endif
    } else if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x200) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        PlaySoundEffect(self->sound, 7, 0);
        self->selected->prevPage(self, self->selected);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        PlaySoundEffect(self->sound, 7, 0);
        self->selected->nextPage(self, self->selected);
    } else if (repeat & 0x400000) {
        self->selected->scroll(self, 2, self->selected);
    } else if (repeat & 0x800000) {
        self->selected->scroll(self, 3, self->selected);
    } else {
        RucksackButton* button = self->selected;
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
            if (index == RucksackButton::CurrentTab) {
                button = &self->slots[25];
            } else {
                button = &self->slots[index];
            }
        } while (button->icon == NULL);
        if (index != 0x24) {
#ifdef AWL_HOST
            self->Select(index);
#else
            reinterpret_cast<Method1<0x10, 0x70, void, u32>*>(self)->Invoke(index);
#endif
            PlaySoundEffect(self->sound, 1, 0);
        }
    }
}

void DrawCookingMenuWidgets(CookingMenu* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
#ifdef AWL_HOST
    if (!IsDialogueWindowActive() && self->phase == Input) {
        self->cursor.Register(scheduler);
    }
    for (int i = 0; i < self->total; ++i) {
        self->options[i].Register(scheduler);
    }
    for (int i = 0; i < 3; ++i) {
        self->ingredients[i].Register(scheduler);
    }
    for (int i = 0; i < 25; ++i) {
        self->items[i].Register(scheduler);
    }
    if (self->preview.item != NoItem || self->preview.actor != -1) {
        self->preview.Register(scheduler);
    }
    self->left.Register(scheduler);
    self->right.Register(scheduler);
    self->pageLabel.Register(scheduler);
    self->panel.Register(scheduler);
#else
    if (!IsDialogueWindowActive(Field<void*>(self, 0x4C)) && self->mode == 3) {
        reinterpret_cast<DrawElement*>(self->cursor)->Invoke(scheduler);
    }
    for (int i = 0; i < self->total; ++i) {
        reinterpret_cast<DrawElement*>(&self->options[i])->Invoke(scheduler);
    }
    for (int i = 0; i < 3; ++i) {
        reinterpret_cast<DrawElement*>(&self->ingredients[i])->Invoke(scheduler);
    }
    for (u32 i = 0; i < 25; ++i) {
        reinterpret_cast<DrawElement*>(&self->inventory[i])->Invoke(scheduler);
    }
    u8 empty = self->preview.item == NoItem && self->preview.slot == -1;
    if (!empty) {
        reinterpret_cast<DrawElement*>(&self->preview)->Invoke(scheduler);
    }
    reinterpret_cast<DrawElement*>(self->left)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->right)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->caption)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->background)->Invoke(scheduler);
#endif
}

s32 BeginCookingCategorySelection(CookingMenu* self) {
    int i;
    for (i = 0; i < 3; ++i) {
        CookingIcon* slot = &self->ingredients[i];
        SetMenuIconOverlayVisible(slot, 0);
        SetMenuIconItem(slot, 0);
    }
    SelectSlot(self, 0);
    for (i = 0; i < self->total; ++i) {
#ifdef AWL_HOST
        self->options[i].SetColors(labelWhite, labelBlack);
#else
        SetMenuLabelColors(&self->options[i], labelWhite, labelBlack);
#endif
    }
    PositionCookingCategoryCursor(self);
#ifdef AWL_HOST
    self->cursor.enabled = false;
    self->Queue(0x200000F2, 0, 0);
    return 0;
#else
    Field<u8>(self, 0x4A1D) = 0;
    return Field<MenuAction*>(self, 0x4C)->Invoke(0x200000F2, 0, 0);
#endif
}

s32 BeginFirstCookingIngredient(CookingMenu* self) {
    for (int i = 0; i < 3; ++i) {
        ReturnIngredient(self, self->ingredients[i].item);
        CookingIcon* slot = &self->ingredients[i];
        SetMenuIconOverlayVisible(slot, 0);
        SetMenuIconItem(slot, 0);
    }
    SetMenuIconOverlayVisible(&self->ingredients[0], 1);
    SelectSlot(self, 1);
#ifdef AWL_HOST
    self->Queue(0x200000F3, 0, 0);
    return 0;
#else
    return Field<MenuAction*>(self, 0x4C)->Invoke(0x200000F3, 0, 0);
#endif
}

void BeginSecondCookingIngredient(CookingMenu* self) {
    int i;
    for (i = 0; i < 3; ++i) {
        SetMenuIconOverlayVisible(&self->ingredients[i], 0);
    }
    for (i = 1; i < 3; ++i) {
        ReturnIngredient(self, self->ingredients[i].item);
    }
    SetMenuIconItem(&self->ingredients[1], 0);
    SetMenuIconItem(&self->ingredients[2], 0);
    SetMenuIconOverlayVisible(&self->ingredients[1], 1);
}

void PositionCookingCategoryCursor(CookingMenu* self) {
    CookingPoint cursor;
    s32 index = self->index;
#ifdef AWL_HOST
    self->options[index].GetPosition(&cursor);
    cursor.y += 12.0f;
    self->cursor.SetPosition(&cursor);
#else
    reinterpret_cast<Method1<4, 0xC, void, CookingPoint*>*>(&self->options[index])->Invoke(&cursor);
    cursor.y += 12.0f;
    Field<Method1<4, 8, void, CookingPoint*> >(self, 0x47C8).Invoke(&cursor);
#endif
}

s32 ConfirmCookingCategory(CookingMenu* self) {
    s32 index = self->index;
    self->category = self->ids[index];
#ifdef AWL_HOST
    self->options[index].SetColors(labelBlue, labelWhite);
    self->Select(self->selected->id);
#else
    SetMenuLabelColors(&self->options[index], lbl_8034BBA8, labelWhite);
    reinterpret_cast<Method1<0x10, 0x70, void, u8>*>(self)->Invoke(self->selected->id);
#endif
    return AdvanceCookingStep(self);
}

void AddCookingIngredient(CookingMenu* self) {
    s32 item = static_cast<CookingIcon*>(self->selected->icon)->item;
    if (item == 0) {
        return;
    }
    switch (self->step) {
    case 1:
    case 2:
    case 3: {
        SetMenuIconItem(&self->ingredients[self->step - 1], item);
        const ItemInfo& info = itemTable[item];
        if (info.flags & 0x10) {
            self->bag->Change(item, -1);
        }
        PlaySoundEffect(self->sound, 3, 0);
        if (!static_cast<u8>(AdvanceCookingStep(self))) {
#ifdef AWL_HOST
            self->Queue(0, 0, 0);
#else
            Field<MenuAction*>(self, 0x4C)->Invoke(0, 0, 0);
#endif
        }
        break;
    }
    }
}

void CancelCookingStep(CookingMenu* self) {
    switch (self->step) {
    case 0:
#ifdef AWL_HOST
        self->Queue(1, 0, 0);
#else
        Field<MenuAction*>(self, 0x4C)->Invoke(1, 0, 0);
#endif
        break;
    case 1:
    case 2:
    case 3:
        RewindCookingStep(self);
        PlaySoundEffect(self->sound, 2, 0);
        break;
    }
}

void FinalizeCookingMenuResult(CookingMenu* self) {
#ifdef AWL_HOST
    switch (self->transition.exitMode) {
#else
    switch (self->choice) {
#endif
    case 0: {
        CookingData* cooking = CookingData::Instance();
        s32 items[3];
        CollectIngredients(self, items, false);
        cooking->Choose(self->category, items[0], items[1], items[2]);
#ifdef AWL_HOST
        RecordCookedDish(cooking->Result(), cooking->Experience() * 8);
#else
        DishHistory& history = Field<DishHistory>(gSaveGame, 0x11A68);
        history.Register(cooking->Result());
        self->skill->AddExperience(GetCookingExperience(cooking) * 8);
#endif
        break;
    }
    case 1: {
        s32 items[3];
        CollectIngredients(self, items, true);
        break;
    }
    }
}

#ifdef AWL_HOST
void ShowCookingMenuPrompt(CookingMenu* self, const s32* choice, s32 context) {
#else
void ShowCookingMenuPrompt(MenuPrompt* self, const s32* choice, void* context) {
#endif
    switch (*choice) {
    case 0:
        self->Show(0x69, 0, 0, context);
        break;
    case 1:
        self->Show(0x6A, 0, 0, context);
        break;
    }
}

void HandleCookingPromptResult(CookingMenu* self, const s32* choice) {
#ifdef AWL_HOST
    if (*choice != 0 && *choice != 1) {
        return;
    }
    if (gDialogTask->dialog.playback.menu.result == 0) {
        self->transition.exitMode = *choice;
        self->transition.destination = 0x20;
        self->transition.savedCursor = self->selected->id;
        self->phase = StartFadeOut;
    } else if (*choice == 0) {
        self->Queue(1, 0, 0);
    } else if (self->step == 3) {
        RefreshCookingStep(self);
    }
#else
    void* state = gDialogTask;
    switch (*choice) {
    case 0:
        switch (Field<s32>(state, 0x1C0)) {
        case 0:
            self->choice = 0;
            self->action = 0x20;
            self->previous = self->selected->id;
            self->mode = 4;
            break;
        case 1:
        default:
            Field<MenuAction*>(self, 0x4C)->Invoke(1, 0, 0);
            break;
        }
        break;
    case 1:
        switch (Field<s32>(state, 0x1C0)) {
        case 0:
            self->choice = 1;
            self->action = 0x20;
            self->previous = self->selected->id;
            self->mode = 4;
            break;
        case 1:
        default:
            if (self->step == 3) {
                RefreshCookingStep(self);
            }
            break;
        }
        break;
    }
#endif
}
}

#ifdef AWL_HOST
struct CookingCategory {
    u32 requiredLevel;
    s32 category;
    u32 message;
};

extern AgcKeys<18> frameKeys_Wlp1_0800;
extern "C" {
extern Agc cookingGraphics;
extern CookingCategory cookingCategories[];
void CopyMenuLabelText(MenuTextLabel*, const MenuTextBuffer*);
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void PositionMenuPageLabels(PairLabel*, const Point*, const Point*);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
}

static Point CookingPosition(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_0800.entries[index];
    const AgcFrameData* frame = cookingGraphics.Frame(key.root, key.group, key.frame);
    Point position = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return position;
}

extern "C" void BuildCookingCategoryOptions(CookingMenu* self) {
    const u8 level = gSaveGame->player.cookingSkill.level;
    int count = 0;
    for (int i = 0; i < 5; ++i) {
        const CookingCategory& entry = cookingCategories[i];
        if (level >= entry.requiredLevel) {
            const u8* text = GetMessageText(gMessageBank, 0x41, entry.message);
            AssignTextBufferMessage(&self->labels[count], text);
            Point position = CookingPosition(count + 9);
            MenuTextLabel& option = self->options[count];
            option.SetPosition(&position);
            option.SetDepth(800.0f);
            CopyMenuLabelText(&option, &self->labels[count]);
            option.SetColors(labelWhite, labelBlack);
            self->ids[count] = entry.category;
            ++count;
        }
    }
    self->total = count;
}

static void SetIcon(MenuIcon& icon, const Point& position, f32 depth) {
    SetMenuIconItem(&icon, NoItem);
    icon.SetPosition(&position);
    SetMenuIconRotation(&icon, -0.5235988f, 0.2617994f, 0.0f);
    icon.SetDepth(depth);
    icon.showBackground = false;
}

static void SetCookingArrow(IconElement& arrow, u32 frame, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_0800.entries[frame];
    ConfigureIconElement(&arrow, &cookingGraphics, key.root, key.group, key.frame, NULL);
    Point position = CookingPosition(index);
    arrow.SetPosition(&position);
    arrow.SetDepth(900.0f);
}

extern "C" void BuildCookingMenuSlots(CookingMenu* self) {
    const AgcKey& panel = frameKeys_Wlp1_0800.entries[0];
    ConfigureConsoleItem(&self->panel, &cookingGraphics, panel.root, panel.group, panel.frame, NULL);
    self->panel.SetDepth(1000.0f);
    SetCookingArrow(self->left, 16, 5);
    SetCookingArrow(self->right, 17, 6);
    Point first = CookingPosition(14);
    Point second = CookingPosition(15);
    PositionMenuPageLabels(&self->pageLabel, &first, &second);
    self->pageLabel.SetDepth(900.0f);

    for (int i = 0; i < 3; ++i) {
        SetIcon(self->ingredients[i], CookingPosition(i + 2), 900.0f);
        SetMenuIconSelected(&self->ingredients[i], 1);
    }
    Point preview = {0.0f, 0.0f};
    SetIcon(self->preview, preview, 640.0f);
    SetMenuIconSpinning(&self->preview, true);

    const Point grid = CookingPosition(7);
    for (int i = 0; i < 25; ++i) {
        Point cell = {grid.x + 24.0f + (i % 5) * 48, grid.y + 24.0f + (i / 5) * 48};
        SetIcon(self->items[i], cell, 720.0f);
    }
    for (int i = 0; i < RucksackButton::Count; ++i) {
        self->slots[i] = rucksackNavigation[i];
        self->slots[i].icon = i < 25 ? &self->items[i] : NULL;
        self->slots[i].scroll = IgnoreRucksackScroll;
    }
    self->group = 8;
    self->selected = &self->slots[0];
    SetConsoleItemMovement(&self->cursor, true, 0.3f);
    self->cursor.enabled = false;
    self->cursor.SetDepth(660.0f);
}
#else
struct CategoryEntry {
    u32 level;
    s32 category;
    u32 text;
};

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc cookingGraphics;
extern void* gMessageBank;
extern CategoryEntry lbl_2_data_838[];
extern AgcKeys<18> frameKeys_Wlp1_0800;
void SelectFrame_Wlp1_0A41C(AgcFrameSlot*, u32);

extern "C" {
void CopyMenuLabelText(void*, void*);
const u8* GetMessageText(void*, u32, u32);
void* AssignTextBufferMessage(void*, const u8*);
}

// The local cooking resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct CookingFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    CookingFrame()
        : table(consoleAgcNodeVtable), resource(&cookingGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~CookingFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, CookingPoint& point) {
        SelectFrame_Wlp1_0A41C(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, CookingPoint*> SetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

static inline void* Messages() {
    return gMessageBank;
}

extern "C" void BuildCookingCategoryOptions(CookingMenu* self) {
    CookingFrame frame;
    void* messages = Messages();
    u8 level = Field<u8>(gSaveGame, 0x11BB6);
    const CategoryEntry* entry;
    CookingOption* option;
    void* label;
    int count = 0;
    for (int i = 0; i < 5; ++i) {
        entry = &lbl_2_data_838[i];
        if (level >= entry->level) {
            const u8* text = GetMessageText(messages, 0x41, entry->text);
            label = &self->labels[count];
            AssignTextBufferMessage(label, text);
            CookingPoint position;
            frame.Position(count + 9, position);
            option = &self->options[count];
            reinterpret_cast<SetPosition*>(option)->Invoke(&position);
            reinterpret_cast<SetDepth*>(option)->Invoke(800.0f);
            CopyMenuLabelText(option, label);
            SetMenuLabelColors(option, labelWhite, labelBlack);
            self->ids[count] = entry->category;
            ++count;
        }
    }
    self->total = count;
}

extern "C" {
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void PositionMenuPageLabels(void*, CookingPoint*, CookingPoint*);
void SetMenuIconRotation(void*, f32, f32, f32);
void SetMenuIconSpinning(void*, s32);
void SetMenuIconSelected(void*, s32);
void SetConsoleItemMovement(void*, u8, f32);
}

static inline void SetIcon(CookingIcon* icon, CookingPoint* point, f32 depth) {
    reinterpret_cast<SetPosition*>(icon)->Invoke(point);
    SetMenuIconRotation(icon, -0.5235988f, 0.2617994f, 0.0f);
    reinterpret_cast<SetDepth*>(icon)->Invoke(depth);
}

static inline RucksackButton* FindButton(CookingMenu* self, u8 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (self->entries[i].id == id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

extern "C" void BuildCookingMenuSlots(CookingMenu* self) {
    CookingFrame frame;
    CookingPoint position, other;
    ConfigureConsoleItem(self->background, &cookingGraphics, frameKeys_Wlp1_0800.entries[0].root,
                frameKeys_Wlp1_0800.entries[0].group, frameKeys_Wlp1_0800.entries[0].frame, NULL);
    reinterpret_cast<SetDepth*>(self->background)->Invoke(1000.0f);
    ConfigureIconElement(self->left, &cookingGraphics, frameKeys_Wlp1_0800.entries[16].root,
                frameKeys_Wlp1_0800.entries[16].group, frameKeys_Wlp1_0800.entries[16].frame, NULL);
    frame.Position(5, position);
    reinterpret_cast<SetPosition*>(self->left)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->left)->Invoke(900.0f);
    ConfigureIconElement(self->right, &cookingGraphics, frameKeys_Wlp1_0800.entries[17].root,
                frameKeys_Wlp1_0800.entries[17].group, frameKeys_Wlp1_0800.entries[17].frame, NULL);
    frame.Position(6, position);
    reinterpret_cast<SetPosition*>(self->right)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->right)->Invoke(900.0f);
    frame.Position(14, position);
    frame.Position(15, other);
    PositionMenuPageLabels(self->caption, &position, &other);
    reinterpret_cast<SetDepth*>(self->caption)->Invoke(900.0f);

    for (int i = 0; i < 3; ++i) {
        SetMenuIconItem(&self->ingredients[i], 0);
        frame.Position(i + 2, position);
        SetIcon(&self->ingredients[i], &position, 900.0f);
        self->ingredients[i].field1FA = 0;
        SetMenuIconSelected(&self->ingredients[i], 1);
    }
    SetMenuIconItem(&self->preview, 0);
    CookingPoint preview = {0.0f, 0.0f};
    SetIcon(&self->preview, &preview, 640.0f);
    self->preview.field1FA = 0;
    SetMenuIconSpinning(&self->preview, 1);

    frame.Position(7, position);
    int x = position.x;
    int y = position.y;
    frame.Position(8, position);
    x += 24.0f;
    y += 24.0f;
    for (u32 i = 0; i < 25; ++i) {
        SetMenuIconItem(&self->inventory[i], 0);
        CookingPoint cell = {0.0f, 0.0f};
        cell.x = x + static_cast<int>(i % 5) * 48;
        cell.y = y + static_cast<int>(i / 5) * 48;
        SetIcon(&self->inventory[i], &cell, 720.0f);
        self->inventory[i].field1FA = 0;
    }

    for (int i = 0; i < RucksackButton::Count; ++i) {
        self->slots[i] = rucksackNavigation[i];
        self->slots[i].icon = NULL;
        self->slots[i].scroll = IgnoreRucksackScroll;
    }
    RucksackButton* grid = FindButton(self, 0);
    for (int i = 0; i < 25; ++i) {
        grid->icon = &self->inventory[i];
        ++grid;
    }
    RucksackButton* extra = FindButton(self, 25);
    for (int i = 0; i < 7; ++i) {
        extra->icon = NULL;
        ++extra;
    }
    self->page = 8;
    FindButton(self, 32)->icon = NULL;
    self->selected = FindButton(self, 0);
    SetConsoleItemMovement(self->cursor, 1, 0.3f);
    Field<u8>(self, 0x4A1D) = 0;
    reinterpret_cast<SetDepth*>(self->cursor)->Invoke(660.0f);
}
#endif
