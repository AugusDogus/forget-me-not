#include "game/Field.h"
#include "wlp1/ToolShelf.h"
#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp1/StallMenu.h"
#endif

enum { FirstToolId = 1 };

extern "C" {
void ShowToolShelfCaption(ToolShelf*, s32);
extern s32 lbl_2_data_2D4C[];
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);

void SelectToolShelfEntry(ToolShelf* self, u32 id) {
    ShelfEntry* previous = self->current;
    if (id < ToolShelf::EntryCount) {
        Point point;
        self->current = &self->entries[id];
        self->current->widget->GetPosition(&point);
        self->cursor.SetPosition(&point);
    }
    if (self->current != previous) {
        if (previous) {
            previous->focus(self, previous->widget, false);
        }
        if (self->current) {
            self->current->focus(self, self->current->widget, true);
        }
    }
    s32 item = 0;
    s32 slot = self->current->id - FirstToolId;
    if (self->rack->Registered(slot)) {
        item = self->rack->Item(slot);
    }
    ShowToolShelfCaption(self, item);
}

void DrawToolShelfWidgets(ToolShelf* self) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    if (self->scroll > 0.5f) {
        self->left.Register(tasks);
    }
    if (self->scroll < 620.0f) {
        self->right.Register(tasks);
    }
    for (s32 i = 0; i < ToolRack::Count; i++) {
        self->tools[i].Register(tasks);
    }
    self->backgrounds[0].Register(tasks);
    self->backgrounds[1].Register(tasks);
    self->cursor.Register(tasks);
}

void SetToolShelfScrollTarget(ToolShelf* self, u32 id) {
    if (id < ToolShelf::EntryCount) {
        Point point;
        ShelfEntry* entry = &self->entries[id];
        entry->widget->GetPosition(&point);
        f32 half = lbl_2_data_2D4C[id - FirstToolId] >> 1;
        self->remaining = 0.0f;
        if (point.x < -240.0f) {
            self->remaining = 240.0f + point.x - half;
        } else if (240.0f < point.x) {
            self->remaining = point.x - 240.0f + half;
        }
    }
}

#ifdef AWL_HOST
extern ConversationWindow* gDialogTask;
s32 GetEventMessageAnswer(const ConversationWindow*);
void SetDialogueArgument(ConversationWindow*, s32, u32);
#else
extern u8* gDialogTask;
extern u8* gSaveGame;
void SetDialogueArgument(void*, s32, s32);

static inline u8* GetMessages() {
    return gDialogTask;
}
#endif

void ShowToolShelfMessage(ToolShelf* self, const u32* state) {
#ifdef AWL_HOST
    ConversationWindow* messages = gDialogTask;
#else
    u8* messages = GetMessages();
#endif
    SetDialogueArgument(messages, 0, self->rack->Item(self->current->id - FirstToolId));
    switch (*state) {
    case ToolShelfMenu::TakeInHand:
        self->Open(0x61, 0, 1, 0x70);
        break;
    case ToolShelfMenu::TakeInBag:
        self->Open(0x62, 0, 1, 0x70);
        break;
    case ToolShelfMenu::ReturnTool:
        self->Open(0x63, 0, 1, 0x70);
        break;
    case ToolShelfMenu::TakenInHand:
        self->Open(0x64, 0, 1, 0x70);
        break;
    case ToolShelfMenu::TakenInBag:
        self->Open(0x65, 0, 1, 0x70);
        break;
    case ToolShelfMenu::NoRoom:
        self->Open(0x66, 0, 1, 0x70);
        break;
    case ToolShelfMenu::NotCarryingTool:
        self->Open(0x67, 0, 1, 0x70);
        break;
    case ToolShelfMenu::Unregistered:
        self->Open(0x68, 0, 1, 0x70);
        break;
    }
}

}

#include "game/Rucksack.h"

static inline s32 GetToolShelfAnswer() {
#ifdef AWL_HOST
    return GetEventMessageAnswer(gDialogTask);
#else
    return Field<s32>(gDialogTask, 0x1C0);
#endif
}

extern "C" {
void HandleToolShelfChoice(ToolShelf* self, const s32* state) {
#ifdef AWL_HOST
    PlayerStatus& player = gSaveGame->player;
    Rucksack& bag = gSaveGame->rucksack;
#else
    ShelfPlayer& player = Field<ShelfPlayer>(gSaveGame, 0x11CC4);
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
#endif
    s32 slot = self->current->id - FirstToolId;
    s32 item = self->rack->Item(slot);
    switch (*state) {
    case ToolShelfMenu::TakeInHand:
        switch (GetToolShelfAnswer()) {
        case 0:
            self->tools[slot].selected = 0;
            self->rack->Deactivate(slot);
            player.item = item;
            self->Queue(ToolShelfMenu::TakenInHand, 0, 0);
            break;
        case 1:
            break;
        }
        break;
    case ToolShelfMenu::TakeInBag:
        switch (GetToolShelfAnswer()) {
        case 0:
            self->tools[slot].selected = 0;
            self->rack->Deactivate(slot);
            bag.Change(item, 1);
            self->Queue(ToolShelfMenu::TakenInBag, 0, 0);
            break;
        case 1:
            break;
        }
        break;
    case ToolShelfMenu::ReturnTool:
        switch (GetToolShelfAnswer()) {
        case 0:
            if (item == player.item) {
                self->tools[slot].selected = 1;
                player.item = 0;
                self->rack->Activate(slot);
            } else if (bag.FindSlot(item) >= 0) {
                self->tools[slot].selected = 1;
                bag.Change(item, -1);
                self->rack->Activate(slot);
            } else {
                self->Queue(ToolShelfMenu::NotCarryingTool, 0, 0);
            }
            break;
        case 1:
            break;
        }
        break;
    }
}
}

#ifdef AWL_HOST
extern "C" void ResetMenuAudio();

BarnMenu::BarnMenu()
    : entries(buttons), entryCount(StallCount), selected(NULL), barn(&gSaveGame->barn),
      audio(gSoundManager), background(NULL), cursor(NULL), overlay(NULL), mode(0),
      animal(gRuntimeState->field24), assigned(false), action(32), next(32), field1B94(0),
      timer(0), field1B9C(0), field1BA0(0), finished(false) {
    ResetMenuAudio();
    InitializeStallMenuLayout(this);
}

BarnMenu::~BarnMenu() {}
#else
struct Agc;
struct CabinetMenu;

extern "C" {
void InitializeStallMenuLayout(CabinetMenu*);
void ResetMenuAudio();
extern void* gSoundManager;
extern void* gRuntimeState;
}

struct InventoryEntry {
    u8 data[0x38];
};

struct InventoryList {
    InventoryEntry storage[8];
    InventoryEntry* entries;
    s32 count;
    s32 state;

    InventoryList() : entries(storage), count(8) {}
};

struct MenuRequest;

struct InventoryDialog {
    virtual ~InventoryDialog();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual s32 HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    InventoryDialog();
    u8 data[0x1C];
};

struct CabinetSlot {
    CabinetSlot();
    ~CabinetSlot();
    u8 data[0x2AC];
};

struct CabinetMenu : Task, virtual InventoryDialog {
    CabinetMenu();
    virtual ~CabinetMenu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    InventoryList list;
    u8* cabinet;
    void* sound;
    MenuPicture background;
    MenuPicture first;
    MenuPicture second;
    CabinetSlot slots[8];
    s32 index;
    s32 value;
    u8 state;
    s32 width, height;
    s32 selection;
    s32 offsets[3];
    u8 active;
};

CabinetMenu::CabinetMenu()
    : cabinet(gSaveGame + 0x123D0), sound(gSoundManager), background(NULL), first(NULL),
      second(NULL), index(0), value(Field<s32>(gRuntimeState, 0x24)), state(0), width(32),
      height(32), selection(0) {
    offsets[0] = offsets[1] = offsets[2] = 0;
    active = 0;
    ResetMenuAudio();
    InitializeStallMenuLayout(this);
}

CabinetMenu::~CabinetMenu() {}
#endif
