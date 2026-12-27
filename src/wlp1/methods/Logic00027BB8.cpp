#include "game/SeedMaker.h"
#include "game/Agc.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp1/ToolShelf.h"

extern "C" {
extern SoundManager* gSoundManager;
void* GetMenuItemSelection(void*, s32*, s32*);
void ResetMenuAudio();
void InitializeSeedShelfWidgets(SeedShelf*);
void SelectSeedShelfSlot(SeedShelf*, u32);
void RefreshSeedShelfCaption(SeedShelf*);
void RefreshSeedShelfIcons(SeedShelf*);
void RefreshSeedShelfModels(SeedShelf*);
}

SeedShelf::SeedShelf()
    : entries(slots), count(12), selected(NULL), audio(gSoundManager), storage(&gSaveGame->seedMaker),
      state(0), finished(false) {
    result.current = result.next = Exit;
    result.status = result.field0C = result.field10 = result.field14 = 0;
    s32 action = gRuntimeState->field04;
    SeedMaker* maker = storage;
#else
struct SeedMenu;

struct SeedMenuInput {
    s32 field00;
    s32 action;
    u8 field08[0x20];
    s32 source;
    s32 destination;
    s32 field30;
    s32 item;
};

extern "C" {
extern SeedMenuInput* gRuntimeState;
extern u8* gSaveGame;
extern void* gSoundManager;
void* GetMenuItemSelection(SeedMenuInput*, s32*, s32*);
void ResetMenuAudio();
void InitializeSeedShelfWidgets(SeedMenu*);
s32 SelectSeedShelfSlot(SeedMenu*, s32);
void RefreshSeedShelfCaption(SeedMenu*);
void RefreshSeedShelfIcons(SeedMenu*);
void RefreshSeedShelfModels(SeedMenu*);
}

struct SeedDialog {
    SeedDialog();
    virtual ~SeedDialog();
    virtual void Show(s32, s32, s32);
    u8 data[0x1C];
};

struct SeedPicture : VirtualPrefix<4> {
    SeedPicture(Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
                void* target = NULL);
    virtual ~SeedPicture();
    u8 data[0x14C];
};

struct SeedCursor {
    SeedCursor();
    ~SeedCursor();
    u8 data[0x284];
};

struct SeedLabel {
    SeedLabel();
    ~SeedLabel();
    u8 data[0xD0];
};

struct SeedEntry {
    u8 data[0x38];
};

struct SeedList {
    SeedEntry storage[12];
    SeedEntry* entries;
    s32 count;
    s32 state;

    SeedList() : entries(storage), count(12) {}
};

struct SeedMenu : Task, virtual SeedDialog {
    SeedMenu();
    virtual ~SeedMenu();
    virtual s32 BeginUpdate(u32);
    virtual void Open();
    virtual void Close();
    virtual void Refresh();

    SeedPicture slots[12];
    SeedPicture first, second;
    SeedCursor cursor;
    SeedLabel labels[12];
    SeedList list;
    void* audio;
    SeedMaker* maker;
    s32 state, width, height, selection;
    s32 offsets[3];
    u8 active;
};

SeedMenu::SeedMenu()
    : audio(gSoundManager), maker(reinterpret_cast<SeedMaker*>(gSaveGame + 0x14F8)), state(0),
      width(32), height(32), selection(0) {
    offsets[0] = offsets[1] = offsets[2] = 0;
    active = 0;
    s32 action = gRuntimeState->action;
#endif
    ResetMenuAudio();
    InitializeSeedShelfWidgets(this);
    s32 item, quantity;
    if (action == 9) {
#ifdef AWL_HOST
        s32 slot = gRuntimeState->field28;
        item = gRuntimeState->field34;
#else
        s32 slot = gRuntimeState->source;
        item = gRuntimeState->item;
#endif
        if (item != 0) {
            StartSeedMakerSlot(maker, slot, item);
            RefreshSeedShelfIcons(this);
            SelectSeedShelfSlot(this, slot);
            RefreshSeedShelfCaption(this);
#ifdef AWL_HOST
            Queue(7, 0, 0);
#else
            Show(7, 0, 0);
#endif
            return;
        }
    } else if (action == 10) {
#ifdef AWL_HOST
        s32 slot = gRuntimeState->field2C;
#else
        s32 slot = gRuntimeState->destination;
#endif
        GetMenuItemSelection(gRuntimeState, &item, &quantity);
        if (item != 0) {
            if (quantity <= 0) {
                item = 0;
            }
            SetSeedMakerOutput(maker, item, quantity, slot);
            RefreshSeedShelfIcons(this);
            RefreshSeedShelfModels(this);
            SelectSeedShelfSlot(this, slot);
            RefreshSeedShelfCaption(this);
            return;
        }
    }
    SelectSeedShelfSlot(this, 0);
    RefreshSeedShelfCaption(this);
}
