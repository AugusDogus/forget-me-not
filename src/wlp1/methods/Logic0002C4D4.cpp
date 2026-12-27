#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Barn.h"
#include "game/Task.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/OrderCatalog.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp1/StallMenu.h"

extern AgcKeys<21> frameKeys_Wlp1_3048;
extern "C" {
extern u8 padCopyStatus[];
extern ConversationWindow* gDialogTask;
extern void* gMessageBank;
extern Agc feedBoxGraphics, feedBoxIconGraphics;
extern const f32 cursorRate;
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemFirstOverlay(ConsoleItem*, s32);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
const u8* GetMessageText(void*, u32, u32);
s32 ResolveSavedNameIndex(s32);
void SetDialogueString(ConversationWindow*, s32, const u8*);
s32 GetEventMessageAnswer(const ConversationWindow*);
const FarmOrders::CatalogEntry* GetAnimalCatalogEntry(s32);
const FarmOrders::CatalogEntry* GetOwnedAnimalCatalogEntry(s32);
bool IsCattleOrderKind(s32);
}

static void SetStallSprite(ConsoleItem& item, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_3048.entries[index];
    ConfigureConsoleItem(&item, &feedBoxGraphics, key.root, key.group, key.frame, NULL);
}

static void PlaceStallSprite(ConsoleItem& item, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_3048.entries[index];
    const AgcFrameData* frame = feedBoxGraphics.Frame(key.root, key.group, key.frame);
    Point position = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    item.SetPosition(&position);
    item.SetDepth(900.0f);
}

static void ConfigureStall(BarnIcon& stall, const FeedBarn& barn, u32 slot) {
    stall.visible = false;
    stall.pending = false;
    if (barn.Empty(slot)) return;

    const s32 animal = barn.Animal(slot);
    s32 kind;
    switch (animal) {
    case 0x42:
        kind = gSaveGame->orderSelection.data.purchase;
        break;
    case 0x43:
        kind = gSaveGame->statement.orders.data.purchase;
        break;
    case 0x44:
        kind = gRuntimeState->statement.orders.data.purchase;
        break;
    default: {
        const AnimalRecord* record = FindAnimalRecord(&gSaveGame->animals, animal);
        if (!record) return;
        kind = record->kind;
        break;
    }
    }

    stall.pending = animal >= 0x42 && animal <= 0x44;
    if (kind < 0 || kind >= FarmOrders::CatalogSize) return;
    const bool cattle = stall.pending ? IsCattleOrderKind(kind) : barn.Mode(slot) == 0;
    SetStallSprite(stall.marker, cattle ? 18 : 19);
    SetConsoleItemFirstOverlay(&stall.icon, 0);
    if (!stall.pending && kind >= 25 && kind <= 27) {
        ConfigureConsoleItem(&stall.icon, &feedBoxIconGraphics, 0, kind == 27 ? 26 : 27, 0, NULL);
    } else {
        const FarmOrders::CatalogEntry* entry =
            stall.pending ? GetAnimalCatalogEntry(kind) : GetOwnedAnimalCatalogEntry(kind);
        ConfigureConsoleItem(&stall.icon, &feedBoxIconGraphics, entry->root, entry->group, 0, NULL);
    }
    stall.visible = true;
}

extern "C" {
void InitializeStallMenuLayout(BarnMenu* menu) {
    for (u32 i = 0; i < menu->entryCount; ++i) {
        menu->buttons[i] = lbl_2_data_2E88[i];
        menu->buttons[i].sprite = &menu->stalls[i].marker;
    }
    menu->selected = &menu->buttons[0];
    SetStallSprite(menu->background, 0);
    menu->background.SetDepth(1000.0f);
    SetStallSprite(menu->overlay, 17);
    menu->overlay.SetDepth(900.0f);
    for (u32 i = 0; i < menu->entryCount; ++i) {
        BarnIcon& stall = menu->stalls[i];
        ConfigureStall(stall, *menu->barn, i);
        PlaceStallSprite(stall.marker, i + 1);
        PlaceStallSprite(stall.icon, i + 9);
    }
    SetStallSprite(menu->cursor, 20);
    Point position;
    menu->stalls[0].marker.GetPosition(&position);
    menu->cursor.SetTarget(&position);
    menu->cursor.SetDepth(800.0f);
    SetConsoleItemMovement(&menu->cursor, true, cursorRate);
    SelectBarnStall(menu, 0);
}

s32 UpdateStallMenuInput(BarnMenu* menu) {
    const u32 repeat = Field<u32>(padCopyStatus, 0xC);
    const u32 pressed = Field<u32>(padCopyStatus, 8);
    menu->Dispatch();
    if (!menu->HandleInput(repeat, pressed)) {
        HandleStallMenuNavigation(menu, repeat, pressed);
    }
    return 0;
}

void HandleStallMenuNavigation(BarnMenu* menu, u32 repeat, u32 pressed) {
    BarnButton* button = menu->selected;
    if (pressed & 0x100) {
        button->confirm(menu, button);
        return;
    }
    for (u32 i = 0; i < menu->entryCount; ++i) {
        u32 id;
        if (repeat & 0x10000) {
            id = button->up;
        } else if (repeat & 0x20000) {
            id = button->down;
        } else if (repeat & 0x40000) {
            id = button->left;
        } else if (repeat & 0x80000) {
            id = button->right;
        } else {
            return;
        }
        if (id >= menu->entryCount) return;
        button = &menu->entries[id];
        if (button->sprite) {
            SelectBarnStall(menu, id);
            PlaySoundEffect(menu->audio, 1, NULL);
            return;
        }
    }
}

void QueueStallMenuDraw(BarnMenu* menu) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    menu->cursor.Register(tasks);
    if (gSaveGame->facility2) menu->overlay.Register(tasks);
    for (u32 i = 0; i < menu->entryCount; ++i) {
        BarnIcon& stall = menu->stalls[i];
        if (stall.visible) {
            stall.icon.Register(tasks);
            stall.marker.Register(tasks);
        }
    }
    menu->background.Register(tasks);
}

void SelectBarnStall(BarnMenu* menu, u32 id) {
    if (id >= menu->entryCount) return;
    BarnButton* previous = menu->selected;
    menu->selected = &menu->entries[id];
    Point position;
    menu->selected->sprite->GetPosition(&position);
    menu->cursor.SetPosition(&position);
    if (menu->selected != previous) {
        if (previous) previous->setFocus(menu, previous->sprite, false);
        menu->selected->setFocus(menu, menu->selected->sprite, true);
    }
}

void OpenStallSelectionDialog(BarnMenu* menu) {
    const u32 slot = menu->selected->id;
    if (menu->barn->Empty(slot)) {
        menu->Queue(2, 0, 0);
    } else {
        menu->Queue(1, menu->barn->Animal(slot), menu->stalls[slot].pending);
    }
}
}

void BarnMenu::OnStart(const MenuRequest& prompt) {
    const s32 offset = selected->id <= 4 ? -0xD0 : 0x70;
    switch (prompt.type) {
    case 1:
        if (prompt.value) {
            SetDialogueString(gDialogTask, 0, GetMessageText(gMessageBank, 0x41, 0x127));
        } else {
            SetDialogueString(gDialogTask, 0,
                              GetSavedName(&gSaveGame->names, ResolveSavedNameIndex(prompt.message)));
        }
        Open(0x5F, 0, 1, offset);
        break;
    case 2:
        Open(0x60, 0, 1, offset);
        break;
    }
}

void BarnMenu::OnFinish(const s32& type) {
    if (type != 2 || GetEventMessageAnswer(gDialogTask) != 0) return;
    barn->Assign(selected->id, animal);
    assigned = true;
    next = animal == 0x42 ? 6 : 0x20;
    action = 7;
    timer = 0;
    mode = 4;
}
#else
namespace StallMenu {
struct Point {
    f32 x, y;
};

struct Sprite {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&) const;
    virtual void SetDepth(f32);
    virtual void Reserved14();
    virtual void Draw(TaskManager*);
    virtual void Reserved1C();
    virtual void Reserved20();
    virtual void Reserved24();
    virtual void Reserved28();
    virtual void Reserved2C();
    virtual void Reserved30();
    virtual void Reserved34();
    virtual void SetTarget(const Point&);
    u8 data[0x154 - 8];
};

struct Menu;

struct Button {
    typedef void (*Action)(Menu*, Button*);
    u8 id;
    Sprite* sprite;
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
    void (*scroll)(Menu*, s32, Button*);
    void (*setFocus)(Menu*, Sprite*, bool);
    u8 field30;
    u16 field32;
    u16 field34;
};

struct Stall {
    Sprite icon;
    Sprite marker;
    u8 pending;
    u8 visible;
};

struct Dialog {
    virtual ~Dialog();
    virtual void Begin(s32, s32, s32);
    virtual void Reserved10();
    virtual void Update();
    virtual u8 Handle(u32, u32);
    virtual void Show(s32, s32, s32, s32);
};

struct Menu {
    u8 prefix[0x4C];
    Dialog* dialog;
    Button buttons[8];
    Button* entries;
    u32 entryCount;
    Button* selected;
    Barn* barn;
    void* audio;
    Sprite background;
    Sprite cursor;
    Sprite overlay;
    Stall stalls[8];
    s32 mode;
    s32 animal;
    u8 assigned;
    s32 action;
    s32 next;
    s32 field1B94;
    s32 timer;
};

struct Icon {
    u16 root;
    u16 group;
    u8 frame;
};

struct Prompt {
    s32 action;
    s32 animal;
    s32 pending;
};
} // namespace StallMenu

using namespace StallMenu;
extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc feedBoxGraphics;
extern AgcKeys<21> frameKeys_Wlp1_3048;
void SelectFrame_Wlp1_2D458(AgcFrameSlot*, u32);

// The local barn resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct StallFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    StallFrame()
        : table(consoleAgcNodeVtable), resource(&feedBoxGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~StallFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, Point& point) {
        SelectFrame_Wlp1_2D458(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

extern "C" {
extern u8 padCopyStatus[];
extern u8* gSaveGame;
extern void* gDialogTask;
extern void* gMessageBank;
extern void* gRuntimeState;
extern Button lbl_2_data_2E88[8];
extern Agc lbl_2_bss_2E0;
extern const f32 lbl_2_rodata_1400[];
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void ConfigureConsoleItem(Sprite*, Agc*, u16, u16, u8, AgcFrameSlot*);
void SetConsoleItemFirstOverlay(Sprite*, s32);
void SetConsoleItemMovement(Sprite*, u8, f32);
const s32* FindAnimalRecord(void*, s32);
const u8* GetMessageText(void*, u32, u32);
const u8* GetSavedName(void*, s32);
s32 ResolveSavedNameIndex(s32);
void SetDialogueString(void*, s32, const u8*);
s32 PlaySoundEffect(void*, s32, s32);
const Icon* GetAnimalCatalogEntry(s32);
const Icon* GetOwnedAnimalCatalogEntry(s32);
u8 IsCattleOrderKind(s32);
void HandleStallMenuNavigation(Menu*, u32, u32);
void SelectBarnStall(Menu*, u32);
}

static inline Button* FindButton(Menu* menu, u8 id) {
    for (u32 i = 0; i < menu->entryCount; ++i) {
        if (menu->entries[i].id == id) {
            return &menu->entries[i];
        }
    }
    return NULL;
}

static inline void SetSprite(Sprite* sprite, u32 key) {
    ConfigureConsoleItem(sprite, &feedBoxGraphics, frameKeys_Wlp1_3048.entries[key].root,
                frameKeys_Wlp1_3048.entries[key].group, frameKeys_Wlp1_3048.entries[key].frame,
                NULL);
}

static inline void SetPending(Stall& stall, s32 id, int& root, int& group, s32& key) {
    const Icon* icon = GetAnimalCatalogEntry(id);
    key = IsCattleOrderKind(id) ? 18 : 19;
    stall.pending = 1;
    root = icon->root;
    group = icon->group;
}

extern "C" {
void InitializeStallMenuLayout(Menu* menu) {
    StallFrame frame;
    Point position;
    u8* animals = &Field<u8>(gSaveGame, 0x27E60);
    for (int i = 0; i < 8; ++i) {
        menu->buttons[i] = lbl_2_data_2E88[i];
    }
    Button* button = FindButton(menu, 0);
    for (int i = 0; i < 8; ++i) {
        button->sprite = &menu->stalls[i].marker;
        ++button;
    }
    menu->selected = FindButton(menu, 0);
    SetSprite(&menu->background, 0);
    menu->background.SetDepth(1000.0f);
    SetSprite(&menu->overlay, 17);
    menu->overlay.SetDepth(900.0f);
    for (u32 i = 0; i < 8; ++i) {
        if (menu->barn->Empty(i)) {
            menu->stalls[i].pending = 0;
            menu->stalls[i].visible = 0;
        } else {
            menu->stalls[i].pending = 0;
            menu->stalls[i].visible = 1;
            s32 animal = menu->barn->Animal(i);
            int root, group;
            s32 key;
            switch (animal) {
            case 0x42:
                SetPending(menu->stalls[i], Field<u8>(Field<void*>(gSaveGame, 0x111DC), 0x2E),
                           root, group, key);
                break;
            case 0x43:
                SetPending(menu->stalls[i], gSaveGame[0x11536], root, group, key);
                break;
            case 0x44:
                SetPending(menu->stalls[i], Field<u8>(gRuntimeState, 0x35E), root, group, key);
                break;
            default: {
                const Icon* icon = GetOwnedAnimalCatalogEntry(*FindAnimalRecord(animals, animal));
                key = menu->barn->Mode(i) == 0 ? 18 : 19;
                switch (*FindAnimalRecord(animals, animal)) {
                case 27:
                    root = 0;
                    group = 26;
                    break;
                case 25:
                case 26:
                    root = 0;
                    group = 27;
                    break;
                default:
                    root = icon->root;
                    group = icon->group;
                    break;
                }
                break;
            }
            }
            SetSprite(&menu->stalls[i].marker, key);
            SetConsoleItemFirstOverlay(&menu->stalls[i].icon, 0);
            ConfigureConsoleItem(&menu->stalls[i].icon, &lbl_2_bss_2E0, root, group, 0, NULL);
        }
        frame.Position(i + 1, position);
        menu->stalls[i].marker.SetPosition(position);
        menu->stalls[i].marker.SetDepth(900.0f);
        frame.Position(i + 9, position);
        menu->stalls[i].icon.SetPosition(position);
        menu->stalls[i].icon.SetDepth(900.0f);
    }
    SetSprite(&menu->cursor, 20);
    menu->stalls[0].marker.GetPosition(position);
    menu->cursor.SetTarget(position);
    menu->cursor.SetDepth(800.0f);
    SetConsoleItemMovement(&menu->cursor, 1, lbl_2_rodata_1400[0]);
    SelectBarnStall(menu, 0);
}

s32 UpdateStallMenuInput(Menu* menu) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    menu->dialog->Update();
    if (!menu->dialog->Handle(repeat, pressed)) {
        HandleStallMenuNavigation(menu, repeat, pressed);
    }
    return 0;
}

void HandleStallMenuNavigation(Menu* menu, u32 repeat, u32 pressed) {
    if (pressed & 0x100) {
        menu->selected->confirm(menu, menu->selected);
    } else {
        Button* button = menu->selected;
        u32 id;
        do {
            if (repeat & 0x10000) {
                id = button->up;
            } else if (repeat & 0x20000) {
                id = button->down;
            } else if (repeat & 0x40000) {
                id = button->left;
            } else if (repeat & 0x80000) {
                id = button->right;
            } else {
                return;
            }
            button = &menu->buttons[id];
        } while (button->sprite == NULL);
        if (id != 9) {
            SelectBarnStall(menu, id);
            PlaySoundEffect(menu->audio, 1, 0);
        }
    }
}

void QueueStallMenuDraw(Menu* menu) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    menu->cursor.Draw(scheduler);
    if (gSaveGame[0x299A6]) {
        menu->overlay.Draw(scheduler);
    }
    for (int i = 0; i < 8; ++i) {
        if (menu->stalls[i].visible) {
            menu->stalls[i].icon.Draw(scheduler);
            menu->stalls[i].marker.Draw(scheduler);
        }
    }
    menu->background.Draw(scheduler);
}

void SelectBarnStall(Menu* menu, u32 id) {
    Button* previous = menu->selected;
    if (id < 8) {
        Point position;
        menu->selected = &menu->buttons[id];
        menu->selected->sprite->GetPosition(position);
        menu->cursor.SetPosition(position);
    }
    if (menu->selected != previous) {
        if (previous != NULL)
            previous->setFocus(menu, previous->sprite, false);
        if (menu->selected != NULL)
            menu->selected->setFocus(menu, menu->selected->sprite, true);
    }
}

void OpenStallSelectionDialog(Menu* menu) {
    u32 slot = menu->selected->id;
    if (menu->barn->Empty(slot)) {
        menu->dialog->Begin(2, 0, 0);
    } else {
        menu->dialog->Begin(1, menu->barn->Animal(slot), menu->stalls[slot].pending);
    }
}

void ShowStallMenuMessage(Menu* menu, const Prompt* prompt) {
    void* message = gDialogTask;
    u8* names = gSaveGame + 0x11D00;
    s32 offset = menu->selected->id <= 4 ? -0xD0 : 0x70;
    switch (prompt->action) {
    case 1:
        if (prompt->pending) {
            SetDialogueString(message, 0, GetMessageText(gMessageBank, 0x41, 0x127));
        } else {
            SetDialogueString(message, 0, GetSavedName(names, ResolveSavedNameIndex(prompt->animal)));
        }
        menu->dialog->Show(0x5F, 0, 1, offset);
        break;
    case 2:
        menu->dialog->Show(0x60, 0, 1, offset);
        break;
    }
}

void HandleStallMenuChoice(Menu* menu, const Prompt* prompt) {
    switch (prompt->action) {
    case 2:
        switch (Field<s32>(gDialogTask, 0x1C0)) {
        case 0:
            menu->barn->Assign(menu->selected->id, menu->animal);
            menu->assigned = 1;
            if (menu->animal == 0x42) {
                menu->next = 6;
            } else {
                menu->next = 0x20;
            }
            menu->action = 7;
            menu->timer = 0;
            menu->mode = 4;
            break;
        case 1:
            break;
        }
        break;
    }
}
}
#endif
