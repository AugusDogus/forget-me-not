#include "game/Task.h"
#include "game/Agc.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "wlp1/StorageWindow.h"

extern "C" {
void ResetMenuAudio();
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
void ApplyMenuCaptionName(NamedLabel*);
void ShowClippedLabel(ClippedLabel*);
void HideClippedLabel(ClippedLabel*);
void HandleStorageInput(StorageWindow*, u32, u32);
StorageWindow* CloseStorageWindow(StorageWindow*);
void SetStorageIconFocus(StorageWindow*, ConsoleElement*, bool);
void PositionStorageIcons(StorageWindow*, MenuIcon*, Point*, Point*);
}

StorageWindow::StorageWindow()
    : selected(NULL), entries(buttons), count(25), bag(&gSaveGame->rucksack), box(NULL),
      hand(&gSaveGame->player), sound(gSoundManager), state(0), transfer(), selection(),
      result(), finished(false) {
    transfer.position = -1;
    result.current = result.next = 0x20;
    ResetMenuAudio();
}

StorageWindow::~StorageWindow() {}

StorageButton* StorageWindow::Find(u32 id) {
    for (u32 i = 0; i < count; ++i) {
        if (entries[i].id == id) return &entries[i];
    }
    return NULL;
}

void StorageWindow::HandleControls(u32 repeat, u32 pressed) {
    HandleStorageInput(this, repeat, pressed);
}

void StorageWindow::CloseMenu() {
    CloseStorageWindow(this);
}

void StorageWindow::Focus(ConsoleElement* widget, bool selected) {
    SetStorageIconFocus(this, widget, selected);
}

void StorageWindow::PositionIcons(MenuIcon* icons, Point* start, Point* end) {
    PositionStorageIcons(this, icons, start, end);
}

void StorageWindow::ShowCaption() {
    caption.enabled = true;
    ShowClippedLabel(&caption);
}

void StorageWindow::ShowCaption(const StorageText& text) {
    SetMenuCaptionName(&caption, &text);
    ApplyMenuCaptionName(&caption);
    ShowCaption();
}

void StorageWindow::HideCaption() {
    caption.enabled = false;
    HideClippedLabel(&caption);
}

#else
extern "C" {
void ResetMenuAudio();
extern u8* gSaveGame;
extern void* gSoundManager;
}

namespace StorageScreen {
struct Anchor {
    u32 field00;
    virtual void SetPosition(const void*);
    virtual void GetPosition(void*);
    virtual void SetDepth(f32);
};

struct Sprite : Anchor {
    u8 data[0x154 - 8];
    Sprite(Agc* agc = NULL, u16 root = 0, u16 group = 0, u8 frame = 0, void* parent = NULL);
    virtual void Reserved14();
    virtual void Draw(TaskManager*);
    virtual void Reserved1C();
    virtual void Reserved20();
    virtual void Reserved24();
    virtual void Reserved28();
    virtual void Reserved2C();
    virtual void Reserved30();
    virtual ~Sprite();
    virtual void Reserved38();
    virtual void Reserved3C();
};

struct Icon {
    u8 data[0x250];
    Icon(f32 depth = 500.0f);
    ~Icon();
};

struct Arrow {
    u8 data[0x190];
    Arrow(s32 mode = 1, Agc* agc = NULL, u16 root = 0, u16 group = 0, u8 frame = 0,
          void* parent = NULL);
    ~Arrow();
};

struct Caption {
    u8 data[0x158];
    Caption(s32 mode = 3);
    ~Caption();
};

struct Panel {
    Icon icons[10];
    Arrow left;
    Arrow right;
    Caption caption;
    s32 first;
    s32 last;
    s32 page;

    Panel() : first(9), last(9), page(0) {}
};

struct Animation {
    u8 data[0xC];
    Animation();
    ~Animation();
};

struct Label {
    u8 data[0x98];
    Label();
    ~Label();
};

struct PositioningInterface {
    virtual ~PositioningInterface() {}

    virtual void Reserved0C();
    virtual void Reserved10();
};

struct CursorDraw : DrawTask {
    u32 field18;

    virtual ~CursorDraw() {}
    virtual s32 Draw(u32);
};

struct CursorBase : Sprite {
    Animation animation;
    Label label;
    PositioningInterface position;
    u8 field1FC[0x258 - 0x1FC];
    CursorDraw drawTask;
    virtual void SetPosition(const void*);
    virtual void SetDepth(f32);
    virtual void Draw(TaskManager*);
    virtual void Reserved40();
};

struct Cursor : CursorBase {
    Animation animation2;
    u32 field280;
    Cursor();
    virtual void Reserved40();
};

struct Control {
    u8 data[0x570];
    Control();
    ~Control();
};

struct Button {
    u8 data[0x38];
};

struct StorageRequest;

struct StateInterface {
    virtual ~StateInterface();
    virtual void Reserved0C();
    virtual void Reserved10();
    virtual void Reserved14();
    virtual void Reserved18();
    virtual void Open(s32, s32, s32, s32);
    virtual void Show(StorageRequest*);
    virtual void Hide(StorageRequest*);
};

struct Shared : StateInterface {
    u8 contents[0x1C];
    Shared();
    virtual ~Shared();
};

// The shared state follows the screen data and has its own table after the menu slots.
struct Screen : Task, virtual Shared {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual void Initialize(Agc*);
    virtual void HandleInput(u32, u32);
    virtual void Reserved5C();
    virtual void DrawMenu();
    virtual void UpdateArrows(u32, u32);
    virtual void InitializeFirstPanel(Agc*);
    virtual void InitializeSecondPanel(Agc*);
    virtual void Reserved70();
    virtual void Reserved74();
    virtual void Reserved78();
    virtual void Reserved7C();
    virtual void Reserved80();
    virtual void Reserved84();
    virtual void Reserved88();
    virtual void Reserved8C();
    virtual void Reserved90();
    virtual void Select(u32);
    virtual void Refresh();
    virtual void Reserved9C();
    virtual u8 OnFirstPanel();
    virtual u8 OnSecondPanel();
    virtual void ReservedA8();
    virtual void ReservedAC();
    virtual void ReservedB0();
    virtual void ReservedB4();
    virtual void ReservedB8();
    virtual void ReservedBC();
    virtual void ReservedC0();
    virtual void ReservedC4();
    virtual void ReservedC8();
    virtual void ReservedCC();
    virtual void ReservedD0();
    virtual void ReservedD4();
    virtual void ReservedD8();
    virtual void ReservedDC();
    virtual void ReservedE0();
    virtual void ReservedE4();
    virtual void ReservedE8();
    virtual void ReservedEC();
    virtual void ReservedF0();
    virtual void ReservedF4();
    virtual void ReservedF8();
    virtual void Show(StorageRequest*);
    virtual void Hide(StorageRequest*);
    virtual void Open(s32, s32, s32, s32);
    virtual void Reserved108();
    virtual void Reserved10C();
    virtual void Reserved110();
    virtual void Reserved114();
    virtual void Reserved118();
    virtual void Reserved11C();
    virtual void Reserved120();
    virtual void Reserved124();
    virtual void Reserved128();
    virtual void Reserved12C();
    virtual void Reserved130();
    virtual void Reserved134();
    virtual bool Accepts(s32 item) = 0;
    virtual u32 Capacity() = 0;
    virtual u32 PageCount() = 0;

    Button buttons[25];
    Button* selected;
    Button* entries;
    u32 count;
    void* rucksack;
    s32 field5D8;
    void* storage;
    void* audio;
    Sprite background;
    Cursor cursor;
    Sprite left;
    Sprite right;
    Icon active;
    Icon preview;
    Panel first;
    Panel second;
    Control control;
    s32 field4DBC;
    s32 field4DC0;
    s32 field4DC4;
    s32 field4DC8;
    s32 field4DCC;
    s32 mode;
    s32 field4DD4;
    s32 field4DD8;
    s32 field4DDC;
    s32 field4DE0;
    s32 field4DE4;
    s32 field4DE8;
    s32 field4DEC;
    u8 field4DF0;
};

Screen::Screen()
    : selected(NULL), entries(buttons), count(25), rucksack(gSaveGame + 0x50), field5D8(0),
      storage(gSaveGame + 0x11B80), audio(gSoundManager), field4DBC(0), field4DC0(0),
      field4DC4(0), field4DC8(0), field4DCC(-1), mode(0), field4DD4(0), field4DD8(0x20),
      field4DDC(0x20), field4DE0(0) {
    field4DE4 = field4DE8 = field4DEC = 0;
    field4DF0 = 0;
    ResetMenuAudio();
}

Screen::~Screen() {}
} // namespace StorageScreen
#endif
