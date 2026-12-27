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

#ifdef AWL_HOST
    virtual ~Tooltip();
#else
    virtual ~Tooltip() {}
#endif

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

#ifdef AWL_HOST
    virtual ~MoneyCounter();
#else
    virtual ~MoneyCounter() {}
#endif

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
