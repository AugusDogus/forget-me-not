#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Rucksack.h"
#include "game/RucksackNavigation.h"
#include "game/Task.h"
#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "dolphin/pad.h"
#include "game/Agc.inl"
#include "game/MessagePlayer.h"
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "wlp1/BreedingMenu.h"

struct MenuPad {
    u32 held, previous, pressed, repeat;
};

extern AgcKeys<13> frameKeys_Wlp1_09B0;
extern "C" {
extern MenuPad padCopyStatus;
extern ConversationWindow* gDialogTask;
extern Agc breedGraphics;
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void PositionMenuPageLabels(PairLabel*, const Point*, const Point*);
void PlayPreviewActorMotion(ModelPreview*, s32, f32);
MenuIcon* SetMenuIconOverlayVisible(MenuIcon*, bool);
MenuIcon* SetMenuIconSpinning(MenuIcon*, bool);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
}

BreedingMenu::BreedingMenu() : step(First) {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    Select(0);
}

static Point BreedingPosition(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_09B0.entries[index];
    const AgcFrameData* frame = breedGraphics.Frame(key.root, key.group, key.frame);
    Point position = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return position;
}

static void SetArrow(IconElement& arrow, u32 index, const Point& position) {
    const AgcKey& key = frameKeys_Wlp1_09B0.entries[index];
    ConfigureIconElement(&arrow, &breedGraphics, key.root, key.group, key.frame, NULL);
    arrow.SetPosition(&position);
    arrow.SetDepth(900.0f);
}

static void SetIcon(MenuIcon& icon, const Point& position, f32 depth) {
    SetMenuIconItem(&icon, NoItem);
    icon.SetPosition(&position);
    SetMenuIconRotation(&icon, -0.5235988f, 0.2617994f, 0.0f);
    icon.SetDepth(depth);
    icon.showBackground = false;
}

void BreedingMenu::BuildSlots() {
    const AgcKey& key = frameKeys_Wlp1_09B0.entries[0];
    ConfigureConsoleItem(&panel, &breedGraphics, key.root, key.group, key.frame, NULL);
    panel.SetDepth(1000.0f);
    SetArrow(left, 11, BreedingPosition(5));
    SetArrow(right, 12, BreedingPosition(6));
    const Point first = BreedingPosition(9), second = BreedingPosition(10);
    PositionMenuPageLabels(&pageLabel, &first, &second);
    pageLabel.SetDepth(900.0f);

    for (int i = 0; i < 2; ++i) {
        SetIcon(inputs[i], BreedingPosition(i + 3), 900.0f);
        SetMenuIconSelected(&inputs[i], 1);
    }
    const Point zero = {0.0f, 0.0f};
    SetIcon(preview, zero, 640.0f);
    SetMenuIconSpinning(&preview, true);
    const Point grid = BreedingPosition(7);
    for (int i = 0; i < 25; ++i) {
        const Point cell = {grid.x + 24.0f + (i % 5) * 48, grid.y + 24.0f + (i / 5) * 48};
        SetIcon(items[i], cell, 720.0f);
    }

    const Point start = BreedingPosition(1), end = BreedingPosition(2);
    const int width = end.x - start.x, height = end.y - start.y;
    const Point center = {start.x + (width >> 1), start.y + (height >> 1)};
    SetActorModelPreview(&model, 0x26);
    model.radius = width >= height ? width : height;
    model.SetPosition(&center);
    model.SetDepth(720.0f);
    PlayPreviewActorMotion(&model, 0, 0.5f);
    LoadModelPreviewGround(&model);

    for (int i = 0; i < RucksackButton::Count; ++i) {
        slots[i] = rucksackNavigation[i];
        slots[i].icon = i < 25 ? &items[i] : NULL;
        slots[i].scroll = IgnoreRucksackScroll;
    }
    selected = &slots[0];
    SetConsoleItemMovement(&cursor, true, 0.3f);
    cursor.enabled = false;
    cursor.SetDepth(660.0f);
}

void BreedingMenu::DrawWidgets() {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuLightingUpdate(tasks);
    model.Register(tasks);
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    cursor.Register(tasks);
    for (int i = 0; i < 2; ++i) inputs[i].Register(tasks);
    for (int i = 0; i < 25; ++i) items[i].Register(tasks);
    if (preview.item != NoItem || preview.actor != -1) preview.Register(tasks);
    left.Register(tasks);
    right.Register(tasks);
    pageLabel.Register(tasks);
    panel.Register(tasks);
}

u8 BreedingMenu::BeginSelection() {
    SetStep(First);
    phase = Input;
    return 0;
}

s32 BreedingMenu::UpdateSelectionInput() {
    const u32 repeat = padCopyStatus.repeat, pressed = padCopyStatus.pressed;
    UpdateTabs(repeat, pressed);
    Dispatch();
    if (!HandleInput(repeat, pressed)) {
        // This grid has no map, hand or Start shortcut.
        HandleControls(repeat, pressed & ~(PAD_BUTTON_X | PAD_TRIGGER_Z | PAD_BUTTON_START));
    }
    return 0;
}

void BreedingMenu::SetStep(Step index) {
    step = index;
    // Keep earlier parents reserved when returning to the second input.
    for (int i = 0; i < 2; ++i) {
        if (i >= step && inputs[i].item != NoItem) {
            bag->Change(inputs[i].item, 1);
            SetMenuIconItem(&inputs[i], NoItem);
        }
        SetMenuIconOverlayVisible(&inputs[i], i == step);
    }
    Refresh();
}

void BreedingMenu::SelectItem() {
    const s32 item = items[selected->id].item;
    if (item == NoItem || !bag->Change(item, -1)) return;
    SetMenuIconItem(&inputs[step], item);
    PlaySoundEffect(sound, 3, NULL);
    if (!gRuntimeState->field48 && step == First) {
        SetStep(Second);
    } else {
        Queue(0, 0, 0);
        UpdateItems();
    }
}

void BreedingMenu::CancelSelection() {
    if (step == First) {
        Queue(1, 0, 0);
    } else {
        SetStep(First);
    }
    PlaySoundEffect(sound, 2, NULL);
}

void BreedingMenu::FinishRequest(const s32& type, s32 offset) {
    const bool inspect = gRuntimeState->field48;
    if (type == 0) Show(inspect ? 0x6C : 0x6B, 0, 0, offset);
    if (type == 1) Show(inspect ? 0x6E : 0x6D, 0, 0, offset);
}

void BreedingMenu::FinishClear(const s32& type) {
    if (type != 0 && type != 1) return;
    if (gDialogTask->dialog.playback.menu.result == 0) {
        transition.exitMode = type;
        transition.destination = 0x20;
        transition.savedCursor = selected->id;
        phase = StartFadeOut;
    } else if (type == 0) {
        Queue(1, 0, 0);
    } else {
        SetStep(step);
    }
}

void BreedingMenu::OnClose() {
    if (transition.exitMode == 0) {
        gRuntimeState->field3C = inputs[0].item;
        gRuntimeState->field40 = inputs[1].item;
    } else {
        for (int i = 0; i < 2; ++i) {
            if (inputs[i].item != NoItem) bag->Change(inputs[i].item, 1);
        }
    }
}
#else
struct BreedingIcon {
    u8 data[0x1E8];
    s32 item;
    s32 slot;
    u8 field1F0[0xA];
    u8 field1FA;
    u8 field1FB[0x55];
};

struct BreedingMenu {
    u8 prefix[0x50];
    RucksackButton buttons[RucksackButton::Count];
    RucksackButton* selected;
    RucksackButton* entries;
    u32 entryCount;
    BreedingIcon inventory[25];
    u8 field41D4[0x4424 - 0x41D4];
    BreedingIcon preview;
    u8 background[0x154];
    u8 cursor[0x154];
    u8 field491C[0x4A4C - 0x491C];
    u8 left[0x190];
    u8 right[0x190];
    u8 caption[0x53AC - 0x4D6C];
    u8 marker[0x547C - 0x53AC];
    Rucksack* rucksack;
    void* field5480;
    u8* audio;
    s32 mode;
    s32 page;
    u8 field5490[0x10];
    s32 action;
    s32 choice;
    s32 previous;
    u8 field54AC[8];
    BreedingIcon inputs[2];
    s32 step;

    s32 SelectedItem() const {
        return static_cast<BreedingIcon*>(selected->icon)->item;
    }
};

struct BreedingPoint {
    f32 x;
    f32 y;
};

typedef Method3<0, 0xC, s32, s32, s32, s32> BreedAction;
typedef Method1<4, 0x18, void, TaskManager*> BreedDraw;

struct BreedPrompt : VirtualSlots<0x10, 0xE4> {
    virtual void Show(s32, s32, s32, void*) = 0;
};

extern "C" {
extern u8 padCopyStatus[];
extern void* gRuntimeState;
extern void* gDialogTask;
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void QueueMenuLightingUpdate(TaskManager*);
void SetMenuIconItem(void*, s32);
void SetMenuIconOverlayVisible(void*, s32);
s32 PlaySoundEffect(u8*, s32, s32);
}

static inline void SelectSlot(BreedingMenu* self, s32 active) {
    u8 index = self->selected->id;
    reinterpret_cast<Method2<0x10, 0xB8, void, BreedingIcon*, s32>*>(self)->Invoke(
        &self->inventory[index], active);
}

extern "C" {
s32 UpdateBreedingSelectionInput(BreedingMenu* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    reinterpret_cast<Method2<0x10, 0x94, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    Field<Method0<0, 0x14, void>*>(self, 0x4C)->Invoke();
    if (!Field<Method2<0, 0x18, u8, u32, u32>*>(self, 0x4C)->Invoke(repeat, pressed)) {
        reinterpret_cast<Method2<0x10, 0xC8, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    }
    return 0;
}

void HandleBreedingInput(BreedingMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];

    if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x200) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selected->prevPage(self, self->selected);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        PlaySoundEffect(self->audio, 7, 0);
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
                button = &self->buttons[25];
            } else {
                button = &self->buttons[index];
            }
        } while (button->icon == NULL);
        if (index != 0x24) {
            reinterpret_cast<Method1<0x10, 0x70, void, u32>*>(self)->Invoke(index);
            PlaySoundEffect(self->audio, 1, 0);
        }
    }
}

void DrawBreedingWidgets(BreedingMenu* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuLightingUpdate(scheduler);
    reinterpret_cast<BreedDraw*>(self->marker)->Invoke(scheduler);
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    reinterpret_cast<BreedDraw*>(self->cursor)->Invoke(scheduler);
    for (int i = 0; i < 2; ++i) {
        reinterpret_cast<BreedDraw*>(&self->inputs[i])->Invoke(scheduler);
    }
    for (u32 i = 0; i < 25; ++i) {
        reinterpret_cast<BreedDraw*>(&self->inventory[i])->Invoke(scheduler);
    }
    u8 empty = self->preview.item == NoItem && self->preview.slot == -1;
    if (!empty) {
        reinterpret_cast<BreedDraw*>(&self->preview)->Invoke(scheduler);
    }
    reinterpret_cast<BreedDraw*>(self->left)->Invoke(scheduler);
    reinterpret_cast<BreedDraw*>(self->right)->Invoke(scheduler);
    reinterpret_cast<BreedDraw*>(self->caption)->Invoke(scheduler);
    reinterpret_cast<BreedDraw*>(self->background)->Invoke(scheduler);
}
}

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc breedGraphics;
extern AgcKeys<13> frameKeys_Wlp1_09B0;
void SelectFrame_Wlp1_0C408(AgcFrameSlot*, u32);

// The local breeding resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct BreedingFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    BreedingFrame()
        : table(consoleAgcNodeVtable), resource(&breedGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~BreedingFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, BreedingPoint& point) {
        SelectFrame_Wlp1_0C408(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, BreedingPoint*> SetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

extern "C" {
void IgnoreRucksackScroll(void*, s32, RucksackButton*);
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, AgcFrameSlot*);
void PositionMenuPageLabels(void*, BreedingPoint*, BreedingPoint*);
void SetActorModelPreview(void*, s32);
void PlayPreviewActorMotion(void*, s32, f32);
void LoadModelPreviewGround(void*);
void SetMenuIconRotation(void*, f32, f32, f32);
void SetMenuIconSpinning(void*, s32);
void SetMenuIconSelected(void*, s32);
void SetConsoleItemMovement(void*, u8, f32);
}

static inline void SetIcon(BreedingIcon* icon, BreedingPoint* point, f32 depth) {
    reinterpret_cast<SetPosition*>(icon)->Invoke(point);
    SetMenuIconRotation(icon, -0.5235988f, 0.2617994f, 0.0f);
    reinterpret_cast<SetDepth*>(icon)->Invoke(depth);
}

static inline RucksackButton* FindButton(BreedingMenu* self, u8 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (self->entries[i].id == id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

extern "C" void BuildBreedingSlots(BreedingMenu* self) {
    BreedingFrame frame;
    BreedingPoint position, other;
    ConfigureConsoleItem(self->background, &breedGraphics, frameKeys_Wlp1_09B0.entries[0].root,
                frameKeys_Wlp1_09B0.entries[0].group, frameKeys_Wlp1_09B0.entries[0].frame, NULL);
    reinterpret_cast<SetDepth*>(self->background)->Invoke(1000.0f);
    ConfigureIconElement(self->left, &breedGraphics, frameKeys_Wlp1_09B0.entries[11].root,
                frameKeys_Wlp1_09B0.entries[11].group, frameKeys_Wlp1_09B0.entries[11].frame, NULL);
    frame.Position(5, position);
    reinterpret_cast<SetPosition*>(self->left)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->left)->Invoke(900.0f);
    ConfigureIconElement(self->right, &breedGraphics, frameKeys_Wlp1_09B0.entries[12].root,
                frameKeys_Wlp1_09B0.entries[12].group, frameKeys_Wlp1_09B0.entries[12].frame, NULL);
    frame.Position(6, position);
    reinterpret_cast<SetPosition*>(self->right)->Invoke(&position);
    reinterpret_cast<SetDepth*>(self->right)->Invoke(900.0f);
    frame.Position(9, position);
    frame.Position(10, other);
    PositionMenuPageLabels(self->caption, &position, &other);
    reinterpret_cast<SetDepth*>(self->caption)->Invoke(900.0f);

    for (int i = 0; i < 2; ++i) {
        SetMenuIconItem(&self->inputs[i], 0);
        frame.Position(i + 3, position);
        SetIcon(&self->inputs[i], &position, 900.0f);
        self->inputs[i].field1FA = 0;
        SetMenuIconSelected(&self->inputs[i], 1);
    }
    SetMenuIconItem(&self->preview, 0);
    BreedingPoint preview = {0.0f, 0.0f};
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
        BreedingPoint cell = {0.0f, 0.0f};
        cell.x = x + static_cast<int>(i % 5) * 48;
        cell.y = y + static_cast<int>(i / 5) * 48;
        SetIcon(&self->inventory[i], &cell, 720.0f);
        self->inventory[i].field1FA = 0;
    }

    frame.Position(1, position);
    int left = position.x;
    int top = position.y;
    frame.Position(2, position);
    int width = static_cast<int>(position.x) - left;
    int height = static_cast<int>(position.y) - top;
    SetActorModelPreview(self->marker, 0x26);
    Field<f32>(self, 0x5474) = width >= height ? width : height;
    BreedingPoint center = {0.0f, 0.0f};
    center.x = left + (width >> 1);
    center.y = top + (height >> 1);
    reinterpret_cast<SetPosition*>(self->marker)->Invoke(&center);
    reinterpret_cast<SetDepth*>(self->marker)->Invoke(720.0f);
    PlayPreviewActorMotion(self->marker, 0, 0.5f);
    LoadModelPreviewGround(self->marker);

    for (int i = 0; i < RucksackButton::Count; ++i) {
        self->buttons[i] = rucksackNavigation[i];
        self->buttons[i].icon = NULL;
        self->buttons[i].scroll = IgnoreRucksackScroll;
    }
    RucksackButton* grid = FindButton(self, 0);
    for (int i = 0; i < 25; ++i) {
        grid->icon = &self->inventory[i];
        ++grid;
    }
    grid = FindButton(self, 25);
    for (int i = 0; i < 7; ++i) {
        grid->icon = NULL;
        ++grid;
    }
    self->page = 0;
    FindButton(self, 32)->icon = NULL;
    self->selected = FindButton(self, 0);
    SetConsoleItemMovement(self->cursor, 1, 0.3f);
    Field<u8>(self, 0x4A1D) = 0;
    reinterpret_cast<SetDepth*>(self->cursor)->Invoke(660.0f);
}

static inline void ReturnItem(BreedingMenu* self, s32 item) {
    if (item != NoItem) {
        self->rucksack->Change(item, 1);
    }
}

static inline void ReturnItems(BreedingMenu* self, s32* items) {
    for (int i = 0; i < 2; ++i) {
        items[i] = self->inputs[i].item;
        ReturnItem(self, items[i]);
    }
}

extern "C" void BeginFirstBreedingInput(BreedingMenu* self) {
    reinterpret_cast<Method1<0x10, 0x70, void, u8>*>(self)->Invoke(self->selected->id);
    for (int i = 0; i < 2; ++i) {
        ReturnItem(self, self->inputs[i].item);
        SetMenuIconOverlayVisible(&self->inputs[i], 0);
        SetMenuIconItem(&self->inputs[i], 0);
    }
    SetMenuIconOverlayVisible(&self->inputs[0], 1);
    SelectSlot(self, 1);
}

static inline void StartSecond(BreedingMenu* self) {
    for (int i = 0; i < 2; ++i) {
        SetMenuIconOverlayVisible(&self->inputs[i], 0);
    }
    ReturnItem(self, self->inputs[1].item);
    SetMenuIconItem(&self->inputs[1], 0);
    SetMenuIconOverlayVisible(&self->inputs[1], 1);
}

static inline void Refresh(BreedingMenu* self) {
    switch (self->step) {
    case 0:
        BeginFirstBreedingInput(self);
        break;
    case 1:
        StartSecond(self);
        break;
    }
    reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
    reinterpret_cast<Method0<0x10, 0x68, void>*>(self)->Invoke();
}

static inline u8 NextStep(BreedingMenu* self) {
    ++self->step;
    if (Field<u8>(gRuntimeState, 0x48)) {
        if (self->step >= 1) {
            --self->step;
            return 0;
        }
    } else if (self->step >= 2) {
        --self->step;
        return 0;
    }
    Refresh(self);
    return 1;
}

extern "C" {

void ResetBreedingStep(BreedingMenu* self) {
    self->step = 0;
    Refresh(self);
}

void CloseBreedingSelection(BreedingMenu* self) {
    switch (self->choice) {
    case 0: {
        void* state = gRuntimeState;
        Field<s32>(state, 0x3C) = self->inputs[0].item;
        Field<s32>(state, 0x40) = self->inputs[1].item;
        break;
    }
    case 1: {
        s32 items[2];
        ReturnItems(self, items);
        break;
    }
    }
}

void SelectBreedingItem(BreedingMenu* self) {
    s32 item = self->SelectedItem();
    if (item != NoItem) {
        switch (self->step) {
        case 0:
        case 1:
            SetMenuIconItem(&self->inputs[self->step], item);
            self->rucksack->Change(item, -1);
            PlaySoundEffect(self->audio, 3, 0);
            if (!NextStep(self)) {
                Field<BreedAction*>(self, 0x4C)->Invoke(0, 0, 0);
            }
            break;
        }
    }
    reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
}

void CancelBreedingSelection(BreedingMenu* self) {
    switch (self->step) {
    case 0:
        Field<BreedAction*>(self, 0x4C)->Invoke(1, 0, 0);
        PlaySoundEffect(self->audio, 2, 0);
        break;
    case 1:
        --self->step;
        if (self->step < 0) {
            ++self->step;
        } else {
            Refresh(self);
        }
        PlaySoundEffect(self->audio, 2, 0);
        break;
    }
    reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
}

void ShowBreedingPrompt(BreedPrompt* self, const s32* choice, void* context) {
    switch (*choice) {
    case 0:
        if (Field<u8>(gRuntimeState, 0x48)) {
            self->Show(0x6C, 0, 0, context);
        } else {
            self->Show(0x6B, 0, 0, context);
        }
        break;
    case 1:
        if (Field<u8>(gRuntimeState, 0x48)) {
            self->Show(0x6E, 0, 0, context);
        } else {
            self->Show(0x6D, 0, 0, context);
        }
        break;
    }
}

void ResolveBreedingPrompt(BreedingMenu* self, const s32* choice) {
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
            Field<BreedAction*>(self, 0x4C)->Invoke(1, 0, 0);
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
            Refresh(self);
            break;
        }
        break;
    }
}
}
#endif
