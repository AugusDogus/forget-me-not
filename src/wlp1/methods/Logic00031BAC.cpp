#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/SaveGame.h"
#include "game/SoundPlayback.h"
#include "wlp1/StatusBook.h"

namespace StatusBook {
extern "C" {
void ResetMenuAudio();
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
void UpdateMenuArrowAnimation(IconElement*);
void UpdateConsoleItemAnimation(ConsoleItem*);
bool QueueMenuTooltipDraw(ClippedLabel*, TaskManager*);
void SetConsoleItemFirstOverlay(ConsoleItem*, s32);
void SetConsoleItemSecondOverlay(ConsoleItem*, s32);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);
NumberCounter* SetNumberCounterValue(NumberCounter*, s32);
void SetMoneyCounterColors(MoneyCounter*, u32, u32);
void SetNumberCounterColors(NumberCounter*, u32, u32);
s32 CountAssetsMenuFodder(Menu*);
s32 CountAssetsMenuFertilizer(Menu*);
extern u8 padCopyStatus[];
}

Point Position(u32 index) {
    const AgcKey& key = frameKeys_Wlp1_34E8.entries[index];
    const AgcFrameData* frame = assetsGraphics.Frame(key.root, key.group, key.frame);
    Point point = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    return point;
}

void Place(ConsoleElement& widget, u32 index) {
    const Point point = Position(index);
    widget.SetPosition(&point);
    widget.SetDepth(900.0f);
}

void SetSprite(ConsoleItem& item, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_34E8.entries[index];
    item.Select(&assetsGraphics, key.root, key.group, key.frame);
}

void SetIcon(Row& row, s32 index, s32 overlay) {
    SetSprite(row.icon, index);
    SetConsoleItemFirstOverlay(&row.icon, overlay);
    SetConsoleItemSecondOverlay(&row.icon, 1);
}

void ShowRows(Menu* menu, s32 count) {
    for (s32 i = count; i < 11; ++i) menu->rows[i].present = 0;
    menu->count = count;
    menu->first = 0;
    PositionVisibleStatusRows(menu, 0);
}

Menu::Menu()
    : sound(gSoundManager), money(12, 500.0f), up(1, NULL, 0, 0, 0, NULL),
      down(1, NULL, 0, 0, 0, NULL), phase(0), first(0), count(0), tab(0), result(), finished(false) {
    result.current = result.next = 0x20;
    ResetMenuAudio();
    SetSprite(background, 0);
    background.SetDepth(1000.0f);
    Place(money, 14);
    money.visible = false;
    SetMoneyCounterValue(&money, gSaveGame->money.amount.value);
    SetMoneyCounterColors(&money, labelWhite, labelBlack);
    Place(fodder, 15);
    SetNumberCounterValue(&fodder, CountAssetsMenuFodder(this));
    SetNumberCounterColors(&fodder, labelWhite, labelBlack);
    Place(fertilizer, 16);
    SetNumberCounterValue(&fertilizer, CountAssetsMenuFertilizer(this));
    SetNumberCounterColors(&fertilizer, labelWhite, labelBlack);
    IconElement* arrows[] = {&up, &down};
    for (s32 i = 0; i < 2; ++i) {
        const AgcKey& key = frameKeys_Wlp1_34E8.entries[85 + i];
        ConfigureIconElement(arrows[i], &assetsGraphics, key.root, key.group, key.frame, NULL);
        Place(*arrows[i], 12 + i);
    }
    for (s32 i = 0; i < 5; ++i) {
        SetSprite(tabs[i], 75 + i);
        Place(tabs[i], i + 1);
    }
    tooltip.SetDepth(660.0f);
    SelectAssetsMenuTab(this, 0);
}

s32 Menu::BeginUpdate(u32) { return UpdateAssetsMenu(this); }

void Menu::UpdateArrows(u32 repeat, u32 pressed) {
    const u8 left = padCopyStatus[0x1C], right = padCopyStatus[0x1D];
    up.steady = (repeat & (0x10000 | 8)) || (pressed & 0x1000000) ||
                ((repeat & 0x1000000) && left >= 145);
    down.steady = !up.steady && ((repeat & (0x20000 | 4)) || (pressed & 0x2000000) ||
                                ((repeat & 0x2000000) && right >= 145));
}

void Menu::HandleControls(u32 repeat, u32 pressed) {
    if (pressed & (0x1000 | 0x200)) {
        PlaySoundEffect(sound, (pressed & 0x1000) ? 3 : 2, NULL);
        result.arguments[0] = tab;
        phase = 4;
    } else if (up.steady || down.steady) {
        Scroll(up.steady ? -1 : 1);
    } else if (repeat & (0x40000 | 1 | 0x80000 | 2)) {
        ChangeTab((repeat & (0x40000 | 1)) ? -1 : 1);
        PlaySoundEffect(sound, 5, NULL);
    } else if (pressed & 0x800) {
        ShowHelp(tab);
    }
}

void Menu::Update() {
    UpdateMenuArrowAnimation(&up);
    UpdateMenuArrowAnimation(&down);
    for (s32 i = first; i < first + 4; ++i) UpdateConsoleItemAnimation(&rows[i].icon);
}

void Menu::RegisterControls() {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    QueueMenuTooltipDraw(&tooltip, tasks);
    if (first > 0) up.Register(tasks);
    if (first + 4 < count) down.Register(tasks);
    money.Register(tasks);
    fodder.Register(tasks);
    fertilizer.Register(tasks);
    for (s32 i = 0; i < 5; ++i) tabs[i].Register(tasks);
    for (s32 i = first; i < first + 4; ++i) {
        Row& row = rows[i];
        if (row.present & 2) row.name.Register(tasks);
        if (row.present & 1) row.icon.Register(tasks);
        if (row.present & 4) row.detail.Register(tasks);
    }
    background.Register(tasks);
}
} // namespace StatusBook
#else
#include "game/AssetRow.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameSelection.h"
#include "game/Task.h"

extern AgcKeys<89> frameKeys_Wlp1_34E8;
extern const u32 labelWhite, labelBlack;
extern Agc assetsGraphics;
extern u8* gSaveGame;
extern void* gSoundManager;
extern u8 padCopyStatus[];

namespace Assets {
#include "game/AgcElement.h"

struct TextBuffer {
    u8 fields[12];
    ~TextBuffer();
};

struct Positioning {
    virtual ~Positioning() {}

    virtual void ReservedC();
    virtual void Reserved10();
};

struct CaptionTask : DrawTask {
    void* owner;

    virtual ~CaptionTask() {}
};

struct Caption : Sprite {
    TextBuffer text;
    Label label;
    Positioning position;
    u8 fields[0x258 - 0x1FC];
    CaptionTask task;

    virtual void SetPosition(const Point&);
    virtual void SetDepth(f32);
    virtual void Register(TaskManager*);

    virtual ~Caption() {}
};

struct Tooltip : Caption {
    TextBuffer description;
    s32 field280;

    Tooltip();

    virtual ~Tooltip() {}

    void RegisterTooltip(TaskManager*);
};

struct CounterImage {
    virtual ~CounterImage() {}

    u8 fields[0xC];
    AgcGroup group;
    AgcAnimation animation;
};

struct CounterStyle {
    virtual ~CounterStyle() {}
};

struct CounterFont : CounterStyle {
    virtual ~CounterFont() {}

    u8 fields[0x48];
};

struct CounterBackground : DrawTask {
    void* owner;

    virtual ~CounterBackground() {}

    virtual s32 Draw(u32);
};

struct CounterDigits : DrawTask {
    void* owner;

    virtual ~CounterDigits() {}

    virtual s32 Draw(u32);
};

struct MoneyCounter : Widget {
    CounterImage image;
    CounterFont font;
    u8 fields[0xFC - 0xF0];
    u8 flag;
    u8 fieldFD[0x118 - 0xFD];
    CounterBackground background;
    CounterDigits digits;
    MoneyCounter(s32 length, f32 depth);

    virtual ~MoneyCounter() {}

    void SetValue(s32 value);
    void SetColors(u32 light, u32 dark);
};

struct Counter : Widget {
    u8 fields[0xAC - 8];
    Counter();
    ~Counter();

    void SetValue(s32 value);
    void SetColors(u32 light, u32 dark);
};

struct Arrow : Widget {
    u8 fields[0x172 - 8];
    u8 pressed;
    u8 tail[0x190 - 0x173];
    Arrow(s32 kind = 1, Agc* agc = NULL, u16 root = 0, u16 group = 0, u16 frame = 0,
          void* parent = NULL);
    ~Arrow();
    void Update();
};

struct Dialog {
    Dialog();
    virtual ~Dialog();
    virtual void ReservedC();
    virtual void Reserved10();
    virtual void Reserved14();
    virtual void Reserved18();
    virtual void Reserved1C();
    virtual void Show(const s32*);
    virtual void Hide();
    u8 fields[0x1C];
};

struct Menu : Task, virtual Dialog {
    Menu();
    virtual ~Menu();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual void Show(const s32*);
    virtual void Hide();

    void Initialize();
    void HandleInput(u32 repeat, u32 pressed);
    void UpdateArrows(u32 repeat, u32 pressed);
    void Update();
    void RegisterControls();
    void Scroll(s32 delta);
    void ChangeTab(s32 delta);
    void SelectTab(s32 index);
    void SetupTab(s32 index);
    s32 CountItem3();
    s32 CountItem1();
    void ShowHelp(s32 tab);

    void* names;
    void* records;
    void* sound;
    Sprite background;
    Tooltip tooltip;
    MoneyCounter money;
    Counter item3, item1;
    Arrow up, down;
    Sprite tabs[5], highlights[5];
    Row rows[11];
    s32 state, top, count, tab;
    s32 current, next, status;
    s32 args[3];
    u8 finished;
};

extern "C" {
void SelectAssetsMenuFrame(Frame*, u32);
void ResetMenuAudio();
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
s32 PlaySoundEffect(void*, s32, s32);
void ConfigureIconElement(Arrow*, Agc*, u16 root, u16 group, u16 frame, Frame* parent);
}

Menu::Menu()
    : names(gSaveGame + 0x11D00), records(gSaveGame + 0x27E60), sound(gSoundManager),
      money(12, 500.0f), state(0), top(0), count(0), tab(0), current(0x20), next(0x20), status(0) {
    args[0] = args[1] = args[2] = 0;
    finished = 0;
    ResetMenuAudio();
    Initialize();
}

Menu::~Menu() {}

inline void Place(Widget& widget, Frame& frame, Point& point, u32 index) {
    SelectAssetsMenuFrame(&frame, index);
    point.x = frame.entry->x;
    point.y = frame.entry->y;
    widget.SetPosition(point);
    widget.SetDepth(900.0f);
}

inline void SetSprite(Sprite& sprite, const AgcKey& key) {
    ConfigureConsoleItem(&sprite, &assetsGraphics, key.root, key.group, key.frame, NULL);
}

inline void SetArrow(Arrow& arrow, const AgcKey& key) {
    ConfigureIconElement(&arrow, &assetsGraphics, key.root, key.group, key.frame, NULL);
}

void Menu::Initialize() {
    Frame frame(&assetsGraphics);
    Point point;

    SetSprite(background, frameKeys_Wlp1_34E8.entries[0]);
    background.SetDepth(1000.0f);

    Place(money, frame, point, 14);
    money.flag = 0;
    money.SetValue(Field<s32>(gSaveGame, 0x11A18));
    money.SetColors(labelWhite, labelBlack);
    Place(item3, frame, point, 15);
    item3.SetValue(CountItem3());
    item3.SetColors(labelWhite, labelBlack);
    Place(item1, frame, point, 16);
    item1.SetValue(CountItem1());
    item1.SetColors(labelWhite, labelBlack);

    SetArrow(up, frameKeys_Wlp1_34E8.entries[85]);
    Place(up, frame, point, 12);
    SetArrow(down, frameKeys_Wlp1_34E8.entries[86]);
    Place(down, frame, point, 13);
    for (u32 i = 0; i < 5; ++i) {
        SetSprite(tabs[i], frameKeys_Wlp1_34E8.entries[75 + i]);
        Place(tabs[i], frame, point, i + 1);
    }
    tooltip.SetDepth(660.0f);
    SetupTab(tab);
    SelectTab(0);
}

void Menu::HandleInput(u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    if (pressed & 0x1000) {
        PlaySoundEffect(sound, 3, 0);
        next = 0x20;
        args[0] = tab;
        state = 4;
    } else if (pressed & 0x200) {
        PlaySoundEffect(sound, 2, 0);
        next = 0x20;
        args[0] = tab;
        state = 4;
    } else if ((repeat & 0x10000) || (repeat & 8) || (pressed & 0x1000000) ||
               ((repeat & 0x1000000) && left >= 145U)) {
        Scroll(-1);
    } else if ((repeat & 0x20000) || (repeat & 4) || (pressed & 0x2000000) ||
               ((repeat & 0x2000000) && right >= 145U)) {
        Scroll(1);
    } else if ((repeat & 0x40000) || (repeat & 1)) {
        ChangeTab(-1);
        PlaySoundEffect(sound, 5, 0);
    } else if ((repeat & 0x80000) || (repeat & 2)) {
        ChangeTab(1);
        PlaySoundEffect(sound, 5, 0);
    } else if (pressed & 0x800) {
        ShowHelp(tab);
    }
}

void Menu::UpdateArrows(u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    if ((repeat & 0x10000) || (repeat & 8) || (pressed & 0x1000000) ||
        ((repeat & 0x1000000) && left >= 145U)) {
        up.pressed = 1;
        down.pressed = 0;
    } else if ((repeat & 0x20000) || (repeat & 4) || (pressed & 0x2000000) ||
               ((repeat & 0x2000000) && right >= 145U)) {
        up.pressed = 0;
        down.pressed = 1;
    } else {
        up.pressed = 0;
        down.pressed = 0;
    }
}

void Menu::Update() {
    up.Update();
    down.Update();
    for (s32 i = top; i < top + 4; ++i) {
        rows[i].icon.Update();
    }
}

void Menu::RegisterControls() {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    tooltip.RegisterTooltip(tasks);
    if (top > 0) {
        up.Register(tasks);
    }
    s32 length = 11;
    if (count < length) {
        length = count;
    }
    if (top + 4 < length) {
        down.Register(tasks);
    }
    money.Register(tasks);
    item3.Register(tasks);
    item1.Register(tasks);
    s32 i;
    for (i = 0; i < 5; ++i) {
        tabs[i].Register(tasks);
    }
    for (i = top; i < top + 4; ++i) {
        if (rows[i].visible & 2) {
            rows[i].label.Register(tasks);
        }
        if (rows[i].visible & 1) {
            rows[i].icon.Register(tasks);
        }
        if (rows[i].visible & 4) {
            rows[i].value.Register(tasks);
        }
    }
    background.Register(tasks);
}
} // namespace Assets
#endif
