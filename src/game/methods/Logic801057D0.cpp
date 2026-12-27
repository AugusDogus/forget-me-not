#include "game/Agc.h"
#include "game/DialogText.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/Message.h"
#include "game/states/States80107BA8.h"

void* operator new(size_t, void*);

struct PagedMenu;
struct QuantityMenu;
struct MenuFrame;
struct MenuLines;
struct MenuTextBlock;

extern "C" {
void ClearItemMenuLines(MenuLines*);
void BeginOpeningAgcWindow(MenuFrame*);
void BeginClosingAgcWindow(MenuFrame*);
void HideMenuFrame(MenuFrame*);
void ConstructStandardItemMenuPanel(PagedMenu*);
void ConstructIdleItemMenuState(PagedMenu*);
}

struct MenuFrame {
    MenuFrame(s32, s32, s32, s32, s32, f32, f32, f32, f32, f32);

    virtual ~MenuFrame() {}
    virtual void Draw(Agc* atlas);

    f32 x, y, width, height;
    u8 fields14[0x25 - 0x14];
    u8 visible;
    u8 fields26[0x38 - 0x26];
};

struct MenuPanel : MenuFrame {
    MenuPanel(s32 type, s32 kind, f32 width, f32 height)
        : MenuFrame(-1, type, 3, 0, 0, 0.0f, 0.0f, width, height, 0.8f), style(kind) {}

    virtual ~MenuPanel() {}

    s32 style;
};

struct StandardMenuPanel : MenuPanel {
    StandardMenuPanel(f32 width = 0.0f, f32 height = 0.0f) : MenuPanel(5, 0, width, height) {}

    virtual ~StandardMenuPanel() {}
};

struct AlternateMenuPanel : MenuPanel {
    AlternateMenuPanel() : MenuPanel(0, 1, 0.0f, 0.0f) {}

    virtual ~AlternateMenuPanel() {}
};

struct MenuLine {
    MenuLine();
    virtual ~MenuLine();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
    MenuLine& operator=(const MenuLine&);
    u32 capacity;
    u8* data;
};

struct MenuLines {
    virtual ~MenuLines() {
        ClearItemMenuLines(this);
    }

    u32 offset, count, blocks;
    MenuTextBlock* first;
};

struct MenuState {
    explicit MenuState(PagedMenu* menu) : menu(menu) {}

    virtual ~MenuState() = 0;
    virtual bool Open(s32, const u32*, s32, u8, s32, f32, f32) { return false; }
    virtual void Update() {}
    virtual void Draw() {}
    virtual bool IsIdle() const { return false; }

    PagedMenu* menu;
};

inline MenuState::~MenuState() {}

struct IdleState : MenuState {
    explicit IdleState(PagedMenu* owner) : MenuState(owner) {}

    virtual ~IdleState();
    virtual bool Open(s32 count, const u32* items, s32 selected, u8 cancel, s32 style, f32 x, f32 y);
    virtual bool IsIdle() const { return true; }
};

struct PagedMenu {
    virtual ~PagedMenu();
    u32 selected;
    u8 cancel;
    MenuLines lines;
    u8 panel[0x3C];
    u8 state[0x1DC];

    MenuPanel* Panel() {
        return reinterpret_cast<MenuPanel*>(panel);
    }

    MenuState* State() {
        return reinterpret_cast<MenuState*>(state);
    }
};

PagedMenu::~PagedMenu() {
    Panel()->~MenuPanel();
    State()->~MenuState();
}

struct MenuPoint {
    f32 x, y;
};

struct MenuMarker {
    MenuMarker(s32, f32);
    virtual void Draw();
    virtual void Move(const MenuPoint& point);
    virtual void GetPosition(MenuPoint& point);
    virtual void SetDepth(f32 depth);
    virtual void SetScale(f32 scale);
    virtual void SetScale(f32 x, f32 y);
    virtual void SetFlag(u8 flag);
    virtual void Select(s32 index);
    virtual void GetOffset(MenuPoint& point);
    virtual u8 RootIndex();
    virtual u8 GroupIndex();

    s32 index;
    f32 depth;
    u8 flag;
    AgcGroup group;
    AgcAnimation animation;
};

struct OpeningState : MenuState {
    explicit OpeningState(PagedMenu* owner) : MenuState(owner) {
        BeginOpeningAgcWindow(menu->Panel());
    }

    virtual ~OpeningState();
    virtual void Update();
    virtual void Draw();
};

inline OpeningState::~OpeningState() {}

struct ActiveState : MenuState {
    explicit ActiveState(PagedMenu* owner)
        : MenuState(owner), cursor(0, 0.2f), previous(2, 0.2f), next(3, 0.2f) {}

    virtual ~ActiveState();
    virtual void Update();
    virtual void Draw();

    MenuMarker cursor, previous, next;
};

ActiveState::~ActiveState() {}

struct ClosingState : MenuState {
    explicit ClosingState(PagedMenu* owner) : MenuState(owner) {
        BeginClosingAgcWindow(menu->Panel());
    }

    virtual ~ClosingState();
    virtual void Update();
    virtual void Draw();
};

ClosingState::~ClosingState() {
    ClearItemMenuLines(&menu->lines);
}

struct QuantityState {
    QuantityState(s32 kind, QuantityMenu* menu) : kind(kind), menu(menu) {}

    s32 kind;

    virtual ~QuantityState() = 0;
    virtual void Update() {}
    virtual void Draw() {}
    virtual bool Open(s32, s32, s32, s8, f32, f32) { return false; }

    QuantityMenu* menu;
};

inline QuantityState::~QuantityState() {}

struct QuantityIdle : QuantityState {
    explicit QuantityIdle(QuantityMenu* menu) : QuantityState(0, menu) {}

    virtual ~QuantityIdle();
    virtual bool Open(s32 value, s32 maximum, s32 minimum, s8 cancel, f32 x, f32 y);
};

inline QuantityIdle::~QuantityIdle() {}

struct QuantityOpening : QuantityState {
    explicit QuantityOpening(QuantityMenu* menu) : QuantityState(1, menu) {}

    virtual ~QuantityOpening();
    virtual void Update();
    virtual void Draw();
};

inline QuantityOpening::~QuantityOpening() {}

struct QuantitySelection : QuantityState {
    explicit QuantitySelection(QuantityMenu* menu)
        : QuantityState(2, menu), up(10, 0.4f), down(11, 0.4f) {}

    virtual ~QuantitySelection();
    virtual void Update();
    virtual void Draw();

    MenuMarker up, down;
    u8 text[8];
};

struct QuantityClosing : QuantityState {
    explicit QuantityClosing(QuantityMenu* menu) : QuantityState(3, menu) {}

    virtual ~QuantityClosing();
    virtual void Update();
    virtual void Draw();
};

inline QuantityClosing::~QuantityClosing() {}

QuantitySelection::~QuantitySelection() {}

static inline void CreateState(s32 kind, void* storage, QuantityMenu* menu) {
    switch (kind) {
    case 1:
        new (storage) QuantityOpening(menu);
        break;
    case 2:
        new (storage) QuantitySelection(menu);
        break;
    case 3:
        new (storage) QuantityClosing(menu);
        break;
    default:
        new (storage) QuantityIdle(menu);
        break;
    }
}

extern "C" void ConstructQuantityMenuState(s32 kind, void* storage, QuantityMenu* menu) {
    CreateState(kind, storage, menu);
}

extern "C" void ChangeQuantityMenuState(s32 kind, QuantityState* state, QuantityMenu* menu) {
    state->~QuantityState();
    CreateState(kind, state, menu);
}

struct QuantityMenu {
    QuantityMenu();
    virtual ~QuantityMenu();
    u8 cancel;
    s32 maximum, minimum, value;
    StandardMenuPanel panel;
    u8 state[0x14C];

    QuantityState* State() {
        return reinterpret_cast<QuantityState*>(state);
    }
};

QuantityMenu::QuantityMenu() : cancel(1), maximum(199), minimum(0), value(-1) {
    ConstructQuantityMenuState(0, state, this);
}

QuantityMenu::~QuantityMenu() {
    State()->~QuantityState();
}

struct MoneyPanel : StandardMenuPanel {
    MoneyPanel();
    virtual ~MoneyPanel();
    u8 text[0x2C];
};

MoneyPanel::MoneyPanel() : StandardMenuPanel(280.0f, 32.0f) {
    HideMenuFrame(this);
}

extern "C" void SetPagedItemMenuStyle(PagedMenu* menu, s32 style) {
    menu->Panel()->~MenuPanel();
    if (style) {
        new (menu->panel) AlternateMenuPanel;
    } else {
        ConstructStandardItemMenuPanel(menu);
    }
}

extern "C" void ChangePagedItemMenuState(PagedMenu* menu, s32 state) {
    menu->State()->~MenuState();
    switch (state) {
    case 1:
        new (menu->state) OpeningState(menu);
        break;
    case 2:
        new (menu->state) ActiveState(menu);
        break;
    case 3:
        new (menu->state) ClosingState(menu);
        break;
    default:
        ConstructIdleItemMenuState(menu);
        break;
    }
}

extern "C" void ConstructStandardItemMenuPanel(PagedMenu* menu) {
    new (menu->panel) StandardMenuPanel;
}

struct MenuFormatter {
    MenuFormatter();

    virtual ~MenuFormatter() {}

    const u8* text[8];
    u32 numbers[8];
    u8 fields44[0x24];
};

struct MenuText : MenuLine {
    explicit MenuText(u32);
    virtual ~MenuText();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
};

struct NumberFormatter {
    NumberFormatter(s32, u8);

    virtual ~NumberFormatter() {}

    s32 digits;
    u8 pad;
};

extern "C" {
extern u32 padCopyStatus[];
extern void* gSoundManager;
extern void* gMessageBank;
extern void* gSaveGame;
extern const u32 lbl_80251AE8[];
extern const u32 lbl_8034AF50;
extern const s32 lbl_8034AF70;
extern const u32 defaultDialogueTextColor, defaultDialogueShadowColor, lbl_8034BBBC, lbl_8034BBC0;
const u8* GetMessageText(void*, u32, u32);
void ResetMessageFormat(MenuFormatter*);
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8*);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8*, const u8*);
u8* FormatNumberField(NumberFormatter*, u8*, s32);
u8* GetTextBufferData(const MenuLine*);
u32 CountMessageGlyphs(const u8*);
const u8* GetItemName(u32);
MenuLine* GetItemMenuLine(MenuLines*, u32);
void AppendItemMenuLine(MenuLines*, const MenuLine&);
void PlaySoundEffect(void*, s32, s32);
void BeginAgcDrawPass();
void EndAgcDrawPass();
void DrawAgcWindowIfVisible(MenuFrame*);
}

extern "C" bool OpenIdlePagedItemMenu(MenuState* self, s32 count, const u32* items, s32 selected, u8 cancel,
                            s32 style, f32 x, f32 y) {
    if (count <= selected) {
        selected = 0;
    }
    SetPagedItemMenuStyle(self->menu, style);
    self->menu->selected = selected;
    self->menu->cancel = cancel;
    MenuPanel* frame = self->menu->Panel();
    frame->x = x;
    frame->y = y;
    frame->width = 430.0f;
    frame->height = 180.0f;
    void* const messages = gMessageBank;
    const u8* line = GetMessageText(messages, 0x41, 0x97);
    for (u32 i = 0; i < count; ++i) {
        u32 item = items[i];
        MenuFormatter formatter;
        const u8* name = GetItemName(item);
        MenuText label(MeasureFormattedMessageBytes(&formatter, name));
        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&label), name);
        ResetMessageFormat(&formatter);
        u32 length = CountMessageGlyphs(GetTextBufferData(&label));
        const u8* format = GetMessageText(messages, 0x41, lbl_80251AE8[length]);
        formatter.text[0] = GetTextBufferData(&label);
        MenuText padded(MeasureFormattedMessageBytes(&formatter, format));
        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&padded), format);
        ResetMessageFormat(&formatter);
        formatter.text[0] = GetTextBufferData(&padded);
        formatter.numbers[0] = (Field<u16>(&itemTable[items[i]], 0xC) * 10u) % 10000u;
        MenuText entry(MeasureFormattedMessageBytes(&formatter, line));
        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&entry), line);
        AppendItemMenuLine(&self->menu->lines, entry);
    }
    ChangePagedItemMenuState(self->menu, 1);
    return true;
}

extern "C" void HandlePagedItemMenuInput(ActiveState* self) {
    void* sound;
    u32 count = self->menu->lines.count;
    u32 selected = self->menu->selected;
    u32 remaining = count % 6;
    u32 pages = count / 6 + (remaining ? 1 : 0);
    u32 page = selected / 6;
    u32 row = selected % 6;
    u32 rows = count < (page + 1) * 6 ? remaining : 6;
    sound = gSoundManager;
    bool changed = false;
    if (padCopyStatus[3] & 0x20000) {
        PlaySoundEffect(sound, 1, 0);
        row = row >= rows - 1 ? 0 : row + 1;
        changed = true;
    } else if (padCopyStatus[3] & 0x10000) {
        PlaySoundEffect(sound, 1, 0);
        row = row == 0 ? rows - 1 : row - 1;
        changed = true;
    } else if ((padCopyStatus[3] & 0x2000000) || (padCopyStatus[3] & 0x80000)) {
        if (page + 1 < pages) {
            PlaySoundEffect(sound, 7, 0);
            row = 0;
            ++page;
            changed = true;
        }
    } else if ((padCopyStatus[3] & 0x1000000) || (padCopyStatus[3] & 0x40000)) {
        if (page != 0) {
            PlaySoundEffect(sound, 7, 0);
            row = 0;
            --page;
            changed = true;
        }
    }
    if (changed) {
        self->menu->selected = row + page * 6;
    } else if (padCopyStatus[2] & 0x100) {
        PlaySoundEffect(sound, 3, 0);
        ChangePagedItemMenuState(self->menu, 3);
    } else if (self->menu->cancel && (padCopyStatus[2] & 0x200)) {
        PlaySoundEffect(sound, 2, 0);
        self->menu->selected = lbl_8034AF50;
        ChangePagedItemMenuState(self->menu, 3);
    }
}

extern "C" void DrawActivePagedItemMenu(ActiveState* self) {
    MenuPanel* panel = self->menu->Panel();
    DrawAgcWindowIfVisible(panel);
    const f32 x = panel->x;
    const f32 y = panel->y;
    const u32 count = self->menu->lines.count;
    const u32 selected = self->menu->selected;
    u32 pages = count / 6 + (count % 6 ? 1 : 0);
    u32 page = selected / 6;
    u32 row = selected % 6;
    u32 start = page * 6;
    u32 rows = count - start < 6 ? count - start : 6;
    const u32 color = panel->style == 0 ? defaultDialogueTextColor : lbl_8034BBBC;
    u32 shadow = panel->style == 0 ? defaultDialogueShadowColor : lbl_8034BBC0;
    for (u32 i = 0; i < rows; ++i) {
        DialogText render(1, 48.0f + x, y + 32.0f * i, 0.5f, 8.0f, color, shadow);
        DrawOutlinedText(&render, GetTextBufferData(GetItemMenuLine(&self->menu->lines, i + start)), 0, 0, 0);
    }
    BeginAgcDrawPass();
    MenuPoint point = {};
    point.x = 36.0f + x;
    point.y = 12.0f + y + 32.0f * row;
    self->cursor.Move(point);
    self->cursor.Draw();
    if (page) {
        MenuPoint previous = {};
        previous.x = x;
        previous.y = 90.0f + y;
        self->previous.Move(previous);
        self->previous.Draw();
    }
    if (page + 1 < pages) {
        MenuPoint next = {};
        next.x = 430.0f + x;
        next.y = 90.0f + y;
        self->next.Move(next);
        self->next.Draw();
    }
    EndAgcDrawPass();
}

extern "C" void HandleQuantityMenuInput(QuantitySelection* self) {
    void* sound = gSoundManager;
    if (padCopyStatus[3] & 0x20000) {
        if (self->menu->value > self->menu->minimum) {
            PlaySoundEffect(sound, 1, 0);
            --self->menu->value;
        }
    } else if (padCopyStatus[3] & 0x10000) {
        if (self->menu->value < self->menu->maximum) {
            PlaySoundEffect(sound, 1, 0);
            ++self->menu->value;
        }
    } else if (padCopyStatus[3] & 0x40000) {
        if (self->menu->value < self->menu->maximum) {
            PlaySoundEffect(sound, 1, 0);
            s32 remaining = self->menu->maximum - self->menu->value;
            self->menu->value += remaining > 10 ? 10 : remaining;
        }
    } else if (padCopyStatus[3] & 0x80000) {
        if (self->menu->value > self->menu->minimum) {
            PlaySoundEffect(sound, 1, 0);
            s32 remaining = self->menu->value - self->menu->minimum;
            self->menu->value -= remaining > 10 ? 10 : remaining;
        }
    } else if (padCopyStatus[2] & 0x100) {
        PlaySoundEffect(sound, 3, 0);
        BeginClosingAgcWindow(&self->menu->panel);
        ChangeQuantityMenuState(3, self->menu->State(), self->menu);
    } else if (self->menu->cancel && (padCopyStatus[2] & 0x200)) {
        PlaySoundEffect(sound, 2, 0);
        self->menu->value = lbl_8034AF70;
        BeginClosingAgcWindow(&self->menu->panel);
        ChangeQuantityMenuState(3, self->menu->State(), self->menu);
    }
}

extern "C" void DrawActiveQuantityMenu(QuantitySelection* self) {
    DrawAgcWindowIfVisible(&self->menu->panel);
    f32 x = self->menu->panel.x;
    f32 y = self->menu->panel.y;
    {
        DialogText render(2, 2.0f + x, 13.0f + y, 0.4f, 0.0f, defaultDialogueTextColor, defaultDialogueShadowColor);
        NumberFormatter number(3, 0);
        DrawOutlinedText(&render, FormatNumberField(&number, self->text, self->menu->value), 0, 0, 0);
    }
    BeginAgcDrawPass();
    if (self->menu->value < self->menu->maximum) {
        MenuPoint up = {};
        up.x = 20.0f + x;
        up.y = 12.0f + y;
        self->up.Move(up);
        self->up.Draw();
    }
    if (self->menu->value > self->menu->minimum) {
        MenuPoint down = {};
        down.x = 20.0f + x;
        down.y = 39.0f + y;
        self->down.Move(down);
        self->down.Draw();
    }
    EndAgcDrawPass();
}

extern "C" void DrawMoneyPanel(MoneyPanel* panel) {
    DrawAgcWindowIfVisible(panel);
    if (panel->visible) {
        MenuFormatter format;
        format.numbers[0] = Field<u32>(gSaveGame, 0x11A18);
        DialogText render(0, 5.0f + panel->x, 3.0f + panel->y, 0.5f, 0.0f, defaultDialogueTextColor,
                          defaultDialogueShadowColor);
        DrawOutlinedText(&render,
                    FormatMessageIntoBuffer(&format, panel->text, GetMessageText(gMessageBank, 0x41, 0x153)), 0, 0,
                    0);
    }
}

IdleState::~IdleState() {}
MoneyPanel::~MoneyPanel() {}

struct ChoiceMenu {
    ChoiceMenu();
    virtual ~ChoiceMenu() {}
    s32 result;
    MenuPoint position;
    MenuLine text;
    MenuPanel* panel;
    u32 color, shadow;
    s32 selected, count;
    u8 cancel;
    u8* state;
    MenuMarker cursor;
    StandardMenuPanel standard;
    AlternateMenuPanel alternate;
};

struct ChoiceLayout : Message {
    virtual ~ChoiceLayout();
    virtual bool Unhandled(const u8* token);
    virtual bool On00(const u8* token);
    virtual bool On01(const u8* token);
    virtual bool On02(const u8* token);
    virtual bool OnWide(const u8* token);

    u32 columns;
    u32 column;
    u32 length;
    u32 rows;
    const u8* end;
    u32 count;
};

extern "C" {
extern u8 choiceMenuStateHandlers[];
extern const u32 labelBlack, labelTransparent;

void ReserveTextBuffer(void*, u32);
void CopyMessageTokens(u8*, const u8*, u32);
f32 CalculateChoiceMenuHeight(ChoiceMenu*, u32);
f32 CalculateChoiceMenuWidth(ChoiceMenu*, u32);
}

static inline void ResetMenu(ChoiceMenu* self) {
    self->panel = NULL;
    self->color = labelBlack;
    self->shadow = labelTransparent;
    self->selected = 0;
    self->count = 0;
    self->cancel = 0;
    self->state = choiceMenuStateHandlers;
}

ChoiceMenu::ChoiceMenu()
    : result(-1), position(MenuPoint()), panel(NULL), color(labelBlack), shadow(labelTransparent),
      selected(0), count(0), cancel(0), state(choiceMenuStateHandlers), cursor(0, 0.2f) {}

extern "C" void ResetChoiceMenu(ChoiceMenu* self) {
    self->result = -1;
    self->position.x = 0.0f;
    self->position.y = 0.0f;
    ResetMenu(self);
}

inline Message::~Message() {}
inline ChoiceLayout::~ChoiceLayout() {}

extern "C" bool TryOpenChoiceMenu(ChoiceMenu* self, int mode, u32 count, const u8* text, s32 selected,
                            u8 cancel, const u8** end, f32 x, f32 y) {
    if (self->state == choiceMenuStateHandlers) {
        self->position.x = x;
        self->position.y = y;
        self->result = -1;
        if (mode == 1) {
            self->panel = &self->alternate;
            self->color = lbl_8034BBBC;
            self->shadow = lbl_8034BBC0;
        } else {
            self->panel = &self->standard;
            self->color = defaultDialogueTextColor;
            self->shadow = defaultDialogueShadowColor;
        }
        ChoiceLayout layout;
        layout.columns = 0;
        layout.column = 0;
        layout.length = 1;
        layout.rows = 0;
        layout.end = NULL;
        layout.count = count;
        const u8* token = text;
        while (token) {
            token = layout.Step(token);
        }
        if (end) {
            *end = layout.end;
        }
        self->selected = selected;
        self->count = count;
        self->cancel = cancel;
        ReserveTextBuffer(&self->text, (layout.length + 3) & ~3u);
        CopyMessageTokens(GetTextBufferData(&self->text), text, layout.length);
        MenuPanel* frame = self->panel;
        frame->x = x;
        frame->y = y;
        f32 height = CalculateChoiceMenuHeight(self, layout.rows);
        f32 width = CalculateChoiceMenuWidth(self, layout.columns);
        frame = self->panel;
        frame->width = width;
        frame->height = height;
        BeginOpeningAgcWindow(self->panel);
        self->state = choiceMenuStateHandlers + 0x18;
        return true;
    }
    return false;
}

extern "C" void PositionChoiceMenuAboveAnchor(ChoiceMenu* self, const MenuPoint& anchor) {
    MenuPanel* frame = self->panel;
    f32 x = anchor.x - (frame->width / 2.0f);
    f32 y = anchor.y - frame->height;
    frame->x = x;
    frame->y = y;
    self->position.x = x;
    self->position.y = y;
}

static inline bool HandleChoices(ChoiceMenu* self) {
    void* sound = gSoundManager;
    if (padCopyStatus[3] & 0x20000) {
        PlaySoundEffect(sound, 1, 0);
        self->selected++;
        if (self->selected > self->count - 1) {
            self->selected = 0;
        }
    } else if (padCopyStatus[3] & 0x10000) {
        PlaySoundEffect(sound, 1, 0);
        self->selected--;
        if (self->selected < 0) {
            self->selected = self->count - 1;
        }
    }
    if (padCopyStatus[2] & 0x100) {
        PlaySoundEffect(sound, 3, 0);
        self->result = self->selected;
        return true;
    }
    if (self->cancel && (padCopyStatus[2] & 0x200)) {
        PlaySoundEffect(sound, 2, 0);
        self->result = -1;
        return true;
    }
    return false;
}

extern "C" void HandleChoiceMenuInput(ChoiceMenu* self) {
    if (HandleChoices(self)) {
        BeginClosingAgcWindow(self->panel);
        self->state = choiceMenuStateHandlers + 0x48;
    }
}

extern "C" void DrawActiveChoiceMenu(ChoiceMenu* self) {
    DrawAgcWindowIfVisible(self->panel);
    MenuPoint point;
    point.x = 36.0f + self->position.x;
    point.y = 12.0f + self->position.y + self->selected * 32;
    BeginAgcDrawPass();
    self->cursor.Move(point);
    self->cursor.Draw();
    EndAgcDrawPass();
    DialogText renderer(0, 48.0f + self->position.x, self->position.y, 0.5f, 8.0f, self->color,
                        self->shadow);
    DrawOutlinedText(&renderer, GetTextBufferData(&self->text), 0, self->count, 0);
}

inline void AgcAnimation::Draw() {
    CurrentGroup().Draw();
}

// The choice, paged and quantity menus share this state table's data pool.
typedef States80107BA8 Owner;

s32 (States80107BA8::*states80107BA8Table[])() = {
    &Owner::SkipIdleChoiceMenuUpdate,
    &Owner::SkipIdleChoiceMenuDraw,
    &Owner::UpdateChoiceMenuOpening,
    &Owner::DrawOpeningChoiceMenu,
    &Owner::HandleChoiceMenuInput,
    &Owner::DrawActiveChoiceMenu,
    &Owner::UpdateChoiceMenuClosing,
    &Owner::DrawClosingChoiceMenu,
};

struct ArrayBlock {
    static void* operator new(size_t, const char*, s32);
    static void operator delete(void*);

    virtual ~ArrayBlock() {}
};

struct MenuTextBlock : ArrayBlock {
    MenuTextBlock() : next(NULL) {}

    virtual ~MenuTextBlock();
    MenuTextBlock* next;
    MenuLine lines[24];
};

extern "C" MenuLine* GetItemMenuLine(MenuLines* self, u32 index) {
    u32 position = index + self->offset;
    MenuTextBlock* block = self->first;
    u32 page = position / 24;
    u32 slot = position % 24;
    for (u32 i = 0; i < page; ++i) {
        block = block->next;
    }
    return &block->lines[slot];
}

extern "C" void AppendItemMenuLine(MenuLines* self, const MenuLine& line) {
    self->count++;
    if (self->count + self->offset > self->blocks * 24) {
        if (self->first) {
            MenuTextBlock* last = self->first;
            while (last->next) {
                last = last->next;
            }
            last->next = new ("SimpleArray.h", 174) MenuTextBlock;
        } else {
            self->first = new ("SimpleArray.h", 178) MenuTextBlock;
        }
        self->blocks++;
    }
    u32 position = self->count;
    position += self->offset;
    --position;
    u32 slot = position % 24;
    MenuTextBlock* block = self->first;
    u32 page = position / 24;
    for (u32 i = 0; i < page; ++i) {
        block = block->next;
    }
    block->lines[slot] = line;
}

extern "C" void ClearItemMenuLines(MenuLines* self) {
    if (self->first) {
        delete self->first;
        self->first = NULL;
    }
    self->offset = 0;
    self->count = 0;
    self->blocks = 0;
}

MenuTextBlock::~MenuTextBlock() {
    if (next) {
        delete next;
    }
}
