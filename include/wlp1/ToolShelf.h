#ifndef WLP1_TOOL_SHELF_H
#define WLP1_TOOL_SHELF_H

#include "game/ConsoleElement.h"
#include "game/Directions.h"
#include "game/ToolRack.h"
#ifdef AWL_HOST
#include "game/ConsoleMenu.h"
#include "game/FrameSelection.h"
#include "game/IconElement.h"
#include "game/MenuTab.h"
#include "game/ModelPreview.h"
#endif

struct MenuRequest;
struct ToolShelf;
struct SeedMaker;
struct SeedShelf;

#ifdef AWL_HOST
typedef MenuDialog ShelfDialog;
#else
struct ShelfDialog {
    ShelfDialog();
    virtual ~ShelfDialog();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    u8 data[0x1C];
};
#endif

struct ShelfWidget : ConsoleElement {
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);
};

#ifdef AWL_HOST
typedef ConsoleItem MenuPicture;
typedef IconElement MenuArrow;
typedef NamedLabel ShelfLabel;
#else
struct MenuText {
    MenuText();
    ~MenuText();
    u8 data[12];
};

struct Agc;

struct MenuPicture : ShelfWidget {
    MenuPicture();
    MenuPicture(Agc* resource, s32 root = 0, s32 group = 0, s32 frame = 0, void* target = NULL);
    virtual ~MenuPicture();
    u8 data[0x14C];
};

struct MenuArrow : ShelfWidget {
    MenuArrow(s32 type, Agc* resource = NULL, s32 root = 0, s32 group = 0, s32 frame = 0,
              void* target = NULL);
    ~MenuArrow();
    u8 data[0x190 - 8];
};

template <int Pass> struct MenuDraw : DrawTask {
    virtual ~MenuDraw() {}
    virtual s32 Draw(u32);

    u32 data;
};

struct MenuCaption {
    MenuCaption(s32 type = 0);
    ~MenuCaption();
    u8 data[0x98];
};

struct MenuLabelStyle {
    virtual ~MenuLabelStyle();

    u8 data[0x5C];
};

struct MenuLabelBase : MenuPicture {
    virtual ~MenuLabelBase() {}

    MenuText text;
    MenuCaption caption;
    MenuLabelStyle style;
    MenuDraw<2> draw;
};

struct MenuLabel : MenuLabelBase {
    MenuLabel();

    virtual ~MenuLabel() {}

    MenuText label;
    u32 data;
};

struct MenuTab : ShelfWidget {
    MenuTab();
    ~MenuTab();
    u8 data[0x64 - 8];
    u8 selected;
    u8 tail[0x84 - 0x65];
};
typedef MenuLabel ShelfLabel;
#endif

namespace ToolShelfMenu {
enum Message {
    TakeInHand = 1,
    TakeInBag,
    ReturnTool,
    TakenInHand,
    TakenInBag,
    NoRoom,
    NotCarryingTool,
    Unregistered
};
}

struct ShelfPlayer {
    s32 item;
    s32 carried;
};

template <class Menu> struct ShelfButton {
    typedef void (*Action)(Menu*, ShelfButton*);

    u8 id;
    ConsoleElement* widget;
    u8 up, down, left, right;
    Action confirm, cancel, buttonX, buttonY, buttonZ;
    Action previous, next;
    void (*category)(Menu*, s32, ShelfButton*);
    void (*focus)(Menu*, ConsoleElement*, bool);
    u8 labelKind;
    u16 label;
    u16 help;
};

typedef ShelfButton<ToolShelf> ShelfEntry;
typedef ShelfButton<SeedShelf> ShelfSlot;

struct ShelfResult {
    s32 current, next, status;
    s32 field0C, field10, field14;
};

#ifdef AWL_HOST
struct ShelfNumber : ModelPreview {
    ShelfNumber() : ModelPreview(500.0f) {}
};
#else
struct ShelfNumber : ShelfWidget {
    ~ShelfNumber();
    u8 data[0xC8 - 8];
    f32 radius;
    bool active, fieldCD, visible;
};
#endif

struct SeedShelf : Task, virtual ShelfDialog {
#ifdef AWL_HOST
    SeedShelf();
#endif
    virtual ~SeedShelf();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    MenuPicture icons[12];
    MenuPicture cursor, background;
    ShelfLabel label;
    ShelfNumber models[12];
    ShelfSlot slots[12];
    ShelfSlot* entries;
    u32 count;
    ShelfSlot* selected;
#ifdef AWL_HOST
    struct SoundManager* audio;
#else
    void* audio;
#endif
    SeedMaker* storage;
    s32 state;
    ShelfResult result;
    bool finished;

    enum Page { SeedMakerPage = 8, Exit = 0x20 };
    void CloseShelf();
};

struct ToolShelf : Task, virtual ShelfDialog {
    ToolShelf();
    virtual ~ToolShelf();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    // Entry zero is a placeholder. The remaining button IDs are one-based.
    static const s32 EntryCount = ToolRack::Count + 1;
    MenuPicture backgrounds[2];
    MenuTab tools[ToolRack::Count];
    ShelfLabel cursor;
    MenuArrow left, right;
    ShelfEntry entries[EntryCount];
    ShelfEntry* table;
    u32 count;
    ShelfEntry* current;
    ToolRack* rack;
    s32 state;
    f32 scroll;
    f32 remaining;
    ShelfResult result;
    bool closed;
};

struct AgcFrameData;
struct AgcFrameSlot;
extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc toolShelfGraphics;
void SelectFrame_Wlp1_2BD74(AgcFrameSlot*, u32);

#ifdef AWL_HOST
extern AgcKeys<70> frameKeys_Wlp1_2C78;
struct ShelfFrame {
    enum { FirstTool = 2, FirstArrow = FirstTool + ToolRack::Count, FirstTab = FirstArrow + 2 };

    void Position(u32 index, Point& point) {
        const AgcKey& key = frameKeys_Wlp1_2C78.entries[index];
        const AgcFrameData* frame = toolShelfGraphics.Frame(key.root, key.group, key.frame);
        point.x = frame->x;
        point.y = frame->y;
    }
};
#else
struct ShelfFrameData {
    void* table;
    Agc* resource;
    Vec position, rotation, scale;
    s16 alpha[4];
    AgcFrameData* frame;

    ShelfFrameData(Agc* agc)
        : table(consoleAgcNodeVtable), resource(agc), position(origin), scale(unitScaleVector) {}
};
#endif

extern "C" {
void InitializeToolShelfWidgets(ToolShelf*);
void PositionToolShelfContents(ToolShelf*, f32 scroll);
void SetToolShelfScrollTarget(ToolShelf*, u32 id);
void UpdateToolShelfScroll(ToolShelf*);
void SelectToolShelfEntry(ToolShelf*, u32 id);
void HandleToolShelfNavigation(ToolShelf*, u32 held, u32 pressed);
}

#endif
