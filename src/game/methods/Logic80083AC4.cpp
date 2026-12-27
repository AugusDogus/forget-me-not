#include "dolphin/gx.h"
#include "game/Agc.inl"
#include "game/Field.h"
#include "game/Rucksack.h"
#include "game/ConsoleItem.h"
#include "game/MenuIcon.h"

#ifdef AWL_HOST
#include "game/Memory.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Shortcut.h"
#include "sdk/world.h"

Task* AwlCreateShortcutMenu() {
    return new ("ObjectSyosakuState.cpp", 0x48A) Shortcut;
}
#else
struct Shortcut;

struct IconElement : ConsoleElement {
    IconElement(s32, Agc*, u16, u16, u8, AgcFrame*);
    virtual ~IconElement();
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);

    u8 data08[0x188];
};

struct ShortcutDraw : DrawTask {
    explicit ShortcutDraw(Shortcut* menu) : owner(menu) {}

    virtual s32 Draw(u32);
    Shortcut* owner;
};

struct Shortcut : Task {
    Shortcut();
    virtual ~Shortcut();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    Agc* resource;
    Rucksack* inventory;
    void* skills;
    void* sound;
    ConsoleItem panel;
    IconElement previous, next;
    MenuTextLabel categoryName, itemName;
    ConsoleItem empty;
    MenuIcon items[3];
    ShortcutDraw draw;
    s32 page;
    s32 cursor[7];
    Point panelAnchor, categoryAnchor, nameAnchor;
    Point currentAnchor, previousAnchor, nextAnchor;
    Point leftAnchor, rightAnchor;
    Point offset;
    s32 selected;
    u8 active;
};

struct ShortcutSave {
    u8 data00[0x39C];
    s32 page;
    s32 cursor[7];
};

#endif

struct ShortcutInput {
    u8 data00[8];
    u32 pressed, repeat;
};

extern "C" {
#ifndef AWL_HOST
extern ShortcutSave* gRuntimeState;
extern u8* gSaveGame;
#endif
extern void* gSoundManager;
extern void* gMessageBank;
extern ShortcutInput padCopyStatus;
extern const u32 labelWhite, labelBlack;
extern Point lbl_8034CCC0, lbl_8034CCC8, lbl_8034CCD0, lbl_8034CCD8, lbl_8034CCE0;
extern Point lbl_8034CCE8, lbl_8034CCF0, lbl_8034CCF8, lbl_8034CD00;
extern Point lbl_8034CD08, lbl_8034CD10, lbl_8034CD18, lbl_8034CD20;
extern Point lbl_8034CD28, lbl_8034CD30, lbl_8034CD38, lbl_8034CD40;
extern Point lbl_8034CD48, lbl_8034CD50, lbl_8034CD58, lbl_8034CD60, lbl_8034CD68;
extern Point lbl_8034CD70, lbl_8034CD78, lbl_8034CD80, lbl_8034CD88;

Agc* GetOperationGuideGraphics();
void InitializeShortcutLayout(Shortcut*);
void UpdateShortcutCategoryName(Shortcut*);
void UpdateShortcutItemName(Shortcut*);
void AnimateShortcutArrows(Shortcut*);
void HandleShortcutNavigation(Shortcut*, u32, u32);
void QueueShortcutDraw(Shortcut*);
void SetShortcutArrowHighlights(Shortcut*, u32, u32);
void EaseShortcutOffset(Shortcut*);
void PositionShortcutElements(Shortcut*);
void SetShortcutPage(Shortcut*, s32);
void SelectShortcutSlot(Shortcut*, s32);
void SetMenuLabelText(MenuTextLabel*, const u8*);
void CopyMenuLabelText(MenuTextLabel*, const MenuTextBuffer*);
void CenterConsoleLabel(MenuTextLabel*);
void SetMenuLabelColors(MenuTextLabel*, u32, u32);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void SetMenuIconSize(MenuIcon*, s32);
MenuIcon* UpdateMenuIconScale(MenuIcon*);
void UpdateMenuIconSpin(MenuIcon*);
const u8* GetMessageText(void*, u32, u32);
s32 PlaySoundEffect(void*, s32, s32);
void BeginAgcDrawPass();
void EndAgcDrawPass();
}

Shortcut::Shortcut()
#ifdef AWL_HOST
    : resource(GetOperationGuideGraphics()), inventory(&gSaveGame->rucksack),
      skills(&gSaveGame->player), sound(gSoundManager), panel(NULL),
#else
    : resource(GetOperationGuideGraphics()), inventory(&Field<Rucksack>(gSaveGame, 0x50)),
      skills(gSaveGame + 0x11B80), sound(gSoundManager), panel(NULL),
#endif
      previous(2, NULL, 0, 0, 0, NULL), next(2, NULL, 0, 0, 0, NULL), categoryName(0), itemName(1),
      empty(NULL), draw(this), panelAnchor(lbl_8034CCC0),
      categoryAnchor(lbl_8034CCC8), nameAnchor(lbl_8034CCD0), currentAnchor(lbl_8034CCD8),
      previousAnchor(lbl_8034CCE0), nextAnchor(lbl_8034CCE8), leftAnchor(lbl_8034CCF0),
      rightAnchor(lbl_8034CCF8), offset(lbl_8034CD00), selected(0), active(0) {
#ifdef AWL_HOST
    page = gRuntimeState->field39C;
    for (s32 i = 0; i < 7; ++i) cursor[i] = gRuntimeState->values[i];
#else
    page = gRuntimeState->page;
    for (s32 i = 0; i < 7; ++i) {
        cursor[i] = gRuntimeState->cursor[i];
    }
#endif
    InitializeShortcutLayout(this);
}

Shortcut::~Shortcut() {
#ifdef AWL_HOST
    gRuntimeState->field39C = page;
    for (s32 i = 0; i < 7; ++i) gRuntimeState->values[i] = cursor[i];
#else
    gRuntimeState->page = page;
    for (s32 i = 0; i < 7; ++i) {
        gRuntimeState->cursor[i] = cursor[i];
    }
#endif
}

extern "C" {
extern Agc shortcutMenuAgc;
AgcKey shortcutPanelKeys[10] = {
    {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {1, 2, 0}, {1, 3, 0},
    {1, 4, 0}, {1, 5, 0}, {1, 6, 0}, {2, 0, 0}, {2, 1, 0},
};
AgcKey shortcutItemKeys[8] = {
    {2, 0, 0}, {3, 0, 0}, {3, 1, 0}, {3, 2, 0},
    {3, 3, 0}, {3, 4, 0}, {3, 5, 0}, {3, 6, 0},
};
}

static inline void LoadArrow(IconElement& item, AgcKey& key) {
    ConfigureIconElement(&item, &shortcutMenuAgc, key.root, key.group, key.frame, NULL);
    item.SetDepth(900.0f);
}

static inline void LoadPanel(ConsoleItem& item, Agc* resource, AgcKey& key) {
    ConfigureConsoleItem(&item, resource, key.root, key.group, key.frame, NULL);
}

static inline void ReadAnchor(AgcFrame& frame, Point& anchor, const AgcKey& key,
                              const Point& initial) {
    frame.entry = frame.resource->Frame(key.root, key.group, key.frame);
    Point position = initial;
    position.x = frame->x;
    position.y = frame->y;
    anchor = position;
}

extern "C" void InitializeShortcutLayout(Shortcut* self) {
    AgcFrame frame(&shortcutMenuAgc);
    LoadPanel(self->panel, &shortcutMenuAgc, shortcutPanelKeys[0]);
    self->panel.SetDepth(1000.0f);
    LoadArrow(self->previous, shortcutPanelKeys[8]);
    LoadArrow(self->next, shortcutPanelKeys[9]);
    self->categoryName.SetDepth(900.0f);
    self->itemName.SetDepth(900.0f);
    LoadPanel(self->empty, self->resource, shortcutItemKeys[0]);
    self->empty.SetDepth(900.0f);

    ReadAnchor(frame, self->panelAnchor, shortcutPanelKeys[0], lbl_8034CD08);
    ReadAnchor(frame, self->currentAnchor, shortcutPanelKeys[3], lbl_8034CD10);
    ReadAnchor(frame, self->previousAnchor, shortcutPanelKeys[4], lbl_8034CD18);
    ReadAnchor(frame, self->nextAnchor, shortcutPanelKeys[5], lbl_8034CD20);
    ReadAnchor(frame, self->leftAnchor, shortcutPanelKeys[6], lbl_8034CD28);
    ReadAnchor(frame, self->rightAnchor, shortcutPanelKeys[7], lbl_8034CD30);
    ReadAnchor(frame, self->categoryAnchor, shortcutPanelKeys[1], lbl_8034CD38);
    ReadAnchor(frame, self->nameAnchor, shortcutPanelKeys[2], lbl_8034CD40);
    SetShortcutPage(self, self->page);
    SelectShortcutSlot(self, self->cursor[self->page]);
}

s32 Shortcut::BeginUpdate(u32) {
    u32 repeat = padCopyStatus.repeat;
    u32 pressed = padCopyStatus.pressed;
    if (active == 1) {
        AnimateShortcutArrows(this);
        EaseShortcutOffset(this);
        PositionShortcutElements(this);
        SetShortcutArrowHighlights(this, repeat, pressed);
        HandleShortcutNavigation(this, repeat, pressed);
        QueueShortcutDraw(this);
    }
    return 0;
}

s32 Shortcut::Draw(u32 events) {
    if (active) {
        BeginAgcDrawPass();
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
        panel.MarkerPass()->Draw(events);
        if (items[1].item) {
            previous.MarkerPass()->Draw(events);
        }
        if (items[2].item) {
            next.MarkerPass()->Draw(events);
        }
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        if (!items[0].item) {
            empty.MarkerPass()->Draw(events);
        }
        EndAgcDrawPass();

        SetMenuLabelColors(&categoryName, labelWhite, labelBlack);
        categoryName.TextPass()->Draw(events);
        if (items[0].item) {
            itemName.TextPass()->Draw(events);
        }
        for (s32 i = 0; i < 3; ++i) {
            if (items[i].item) {
                UpdateMenuIconScale(&items[i]);
                UpdateMenuIconSpin(&items[i]);
                items[i].FourthPass()->Draw(events);
                items[i].MarkerPass()->Draw(events);
                items[i].TextPass()->Draw(events);
            }
        }
    }
    return 0;
}

extern "C" void RefreshShortcutMenu(Shortcut* self) {
    SetShortcutPage(self, self->page);
    SelectShortcutSlot(self, self->cursor[self->page]);
    UpdateShortcutCategoryName(self);
    UpdateShortcutItemName(self);
}

static inline void ChangePage(Shortcut* self, s32 page) {
    SetShortcutPage(self, page);
    SelectShortcutSlot(self, self->cursor[self->page]);
    SetMenuLabelText(&self->categoryName, GetMessageText(gMessageBank, 0x41, self->page + 10));
    CenterConsoleLabel(&self->categoryName);
    PlaySoundEffect(self->sound, 5, 0);
}

extern "C" void HandleShortcutNavigation(Shortcut* self, u32 repeat, u32) {
    if (repeat & 0x40000) {
        SelectShortcutSlot(self, self->cursor[self->page] - 1);
        PlaySoundEffect(self->sound, 1, 0);
    } else if (repeat & 0x80000) {
        SelectShortcutSlot(self, self->cursor[self->page] + 1);
        PlaySoundEffect(self->sound, 1, 0);
    } else if (repeat & 0x400000) {
        ChangePage(self, self->page - 1);
    } else if (repeat & 0x800000) {
        ChangePage(self, self->page + 1);
    }
}

static inline void Ease(f32& offset) {
    f32 delta = offset;
    if (delta > 0.05f || delta < -0.05f) {
        offset -= 0.3f * delta;
    } else {
        offset = 0.0f;
    }
}

extern "C" void EaseShortcutOffset(Shortcut* self) {
    Ease(self->offset.x);
    Ease(self->offset.y);
}

static inline void Position(ConsoleElement& element, const Point& initial, const Point& anchor,
                            f32 x, f32 y) {
    Point position = initial;
    position.x = anchor.x + x;
    position.y = anchor.y + y;
    element.SetPosition(&position);
}

extern "C" void PositionShortcutElements(Shortcut* self) {
    f32 x = self->offset.x;
    f32 y = self->offset.y;
    Point panel = lbl_8034CD48;
    panel.x = x;
    panel.y = y;
    self->panel.SetPosition(&panel);
    Position(self->items[0], lbl_8034CD50, self->currentAnchor, x, y);
    Position(self->items[1], lbl_8034CD58, self->previousAnchor, x, y);
    Position(self->items[2], lbl_8034CD60, self->nextAnchor, x, y);
    Position(self->previous, lbl_8034CD68, self->leftAnchor, x, y);
    Position(self->next, lbl_8034CD70, self->rightAnchor, x, y);
    Position(self->categoryName, lbl_8034CD78, self->categoryAnchor, x, y);
    Position(self->itemName, lbl_8034CD80, self->nameAnchor, x, y);
    Position(self->empty, lbl_8034CD88, self->nameAnchor, x, y);
}

static inline void ShiftIndex(s32& position, s32 step, s32 size) {
    position += step;
    if (position >= size) {
        position = 0;
    }
    if (position < 0) {
        position = size - 1;
    }
}

static inline void SetIcon(MenuIcon& icon, const s32& item, const s32& count) {
    SetMenuIconItem(&icon, item);
    SetMenuIconQuantity(&icon, count);
}

static inline void ResetIcon(MenuIcon& icon) {
    SetMenuIconRotation(&icon, -0.5235988f, 0.2617994f, 0.0f);
    icon.SetDepth(720.0f);
}

extern "C" void SelectShortcutSlot(Shortcut* self, s32 position) {
    s32 step, i, previous, next;
    s32 item;
    s32 count = self->inventory->Count(self->page);
    if (count == 0) {
        for (s32 j = 0; j < 3; ++j) {
            SetMenuIconItem(&self->items[j], 0);
        }
    } else {
        step = -1;
        if (position > self->cursor[self->page]) {
            step = 1;
        }
        s32 size = self->inventory->Size(self->page);
        self->inventory->Slot(self->page, position);
        self->inventory->Read(&item, &count, self->page, position);
        while (!item) {
            ShiftIndex(position, step, size);
            self->inventory->Read(&item, &count, self->page, position);
        }
        SetIcon(self->items[0], item, count);
        self->cursor[self->page] = position;

        // The first and last occupied slots in a full pass are the two neighbors.
        i = position + 1;
        previous = position;
        next = position;
        while (i != position) {
            self->inventory->Read(&item, &count, self->page, i);
            if (item) {
                if (next == position) {
                    next = i;
                }
                previous = i;
            }
            ShiftIndex(i, 1, size);
        }
        if (previous == position) {
            SetMenuIconItem(&self->items[1], 0);
            SetMenuIconItem(&self->items[2], 0);
        } else if (previous == next) {
            if (previous > position) {
                self->inventory->Read(&item, &count, self->page, next);
                SetIcon(self->items[2], item, count);
                SetMenuIconItem(&self->items[1], 0);
            } else {
                self->inventory->Read(&item, &count, self->page, previous);
                SetIcon(self->items[1], item, count);
                SetMenuIconItem(&self->items[2], 0);
            }
        } else {
            self->inventory->Read(&item, &count, self->page, previous);
            SetIcon(self->items[1], item, count);
            self->inventory->Read(&item, &count, self->page, next);
            SetIcon(self->items[2], item, count);
        }
    }

    ResetIcon(self->items[0]);
    SetMenuIconSize(&self->items[0], 2);
    self->items[0].showBackground = false;
    ResetIcon(self->items[1]);
    self->items[1].showBackground = false;
    ResetIcon(self->items[2]);
    self->items[2].showBackground = false;
    self->selected = self->items[0].item;
    TemporaryMenuText text;
    ClearTextBuffer(&self->itemName.text);
    CopyMenuLabelText(&self->itemName, FormatMenuItemName(&text, self->selected));
    CenterConsoleLabel(&self->itemName);
    SetMenuLabelColors(&self->itemName, labelWhite, labelBlack);
}

s32 ShortcutDraw::Draw(u32 events) {
    return owner->Draw(events);
}
