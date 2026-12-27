#include "game/Task.h"
#include "game/FrameSelection.h"
#include "game/Directions.h"
#include "game/GameTime.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp1/Alarm.h"

extern AgcKeys<24> frameKeys_Wlp1_3170;
extern "C" {
extern Agc alarmGraphics;
void ResetMenuAudio();
void GetNextAlarmTime(const void*, GameTime*);
u8 IsAlarmEnabled(const CalendarState*);
}

static void Place(ConsoleElement& widget, u32 index, f32 depth) {
    const AgcKey& key = frameKeys_Wlp1_3170.entries[index];
    const AgcFrameData* frame = alarmGraphics.Frame(key.root, key.group, key.frame);
    const Point point = {static_cast<f32>(frame->x), static_cast<f32>(frame->y)};
    widget.SetPosition(&point);
    widget.SetDepth(depth);
}

static void SetSprite(ConsoleItem& item, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_3170.entries[index];
    item.Select(&alarmGraphics, key.root, key.group, key.frame);
}

static void SetControl(MenuTab& control, u32 index, u32 position, f32 depth) {
    const AgcKey& key = frameKeys_Wlp1_3170.entries[index];
    control.Set(&alarmGraphics, key.root, key.group);
    Place(control, position, depth);
}

AlarmScreen::AlarmScreen()
    : alarm(&gSaveGame->calendar), phase(StartFadeIn), setting(gRuntimeState->field390) {
    ResetMenuAudio();
    SetSprite(background, 0);
    background.SetDepth(1000.0f);
    SetSprite(face, 23);
    Place(face, 1, 720.0f);
    SetSprite(hourHand, 8);
    Place(hourHand, 1, 790.0f);
    SetSprite(minuteHand, 9);
    Place(minuteHand, 1, 795.0f);
    SetSprite(alarmHand, 10);
    Place(alarmHand, 1, 800.0f);
    SetControl(panel, 11, 2, 1000.0f);
    SetSprite(am, 13);
    Place(am, 3, 900.0f);
    SetSprite(pm, 14);
    Place(pm, 3, 900.0f);
    SetControl(first, 15, 4, 900.0f);
    SetControl(second, 17, 5, 900.0f);
    SetControl(optionA, 19, 6, 900.0f);
    SetControl(optionB, 21, 7, 900.0f);

    SetEnabled(IsAlarmEnabled(alarm));
    if (enabled) {
        GameTime time;
        GetNextAlarmTime(alarm, &time);
        setting = (time.Hour() % 12) * 5 + time.Minute() / 12;
    }
    UpdateHands();
}

void AlarmScreen::SetEnabled(bool value) {
    enabled = value;
    panel.SetSelected(value);
    optionA.SetSelected(value);
    optionB.SetSelected(!value);
}
#else
namespace AlarmMenu {

struct Point {
    f32 x, y;
};

struct Anchor {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&) const;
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

struct ControlDraw : DrawTask {
    u32 field18;

    virtual ~ControlDraw() {}

    virtual s32 Draw(u32 events);
};

struct Control : Anchor {
    u8 field08[0x10];
    AgcGroup group;
    u8 field5C[0xC];
    ControlDraw drawTask;

    Control();
    virtual void SetPosition(const Point&);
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

    ~Control() {}
};

struct StateInterface {
    virtual ~StateInterface();
    virtual void Reserved0C();
    virtual void Reserved10();
    virtual void Reserved14();
    virtual void Reserved18();
    virtual void Reserved1C();
    virtual void ShowMessage(const s32*);
    virtual void FinishMessage(const s32*);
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
    virtual void ShowMessage(const s32*);
    virtual void FinishMessage(const s32*);

    u8* alarm;
    Sprite background;
    Sprite face;
    Control panel;
    Control first;
    Control second;
    Control optionA;
    Control optionB;
    Sprite hourHand;
    Sprite minuteHand;
    Sprite alarmHand;
    Sprite am;
    Sprite pm;
    s32 selection;
    s32 setting;
    u8 enabled;
    u8 fieldC3D;
    u8 isMorning;
    s32 fieldC40;
    s32 fieldC44;
    s32 fieldC48;
    s32 fieldC4C;
    s32 fieldC50;
    s32 fieldC54;
    u8 fieldC58;
};
} // namespace AlarmMenu

using namespace AlarmMenu;
extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc alarmGraphics;
extern AgcKeys<24> frameKeys_Wlp1_3170;
void SelectFrame_Wlp1_2EFDC(AgcFrameSlot*, u32);

// The local alarm resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct AlarmFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    AlarmFrame()
        : table(consoleAgcNodeVtable), resource(&alarmGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~AlarmFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, Point& point) {
        SelectFrame_Wlp1_2EFDC(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

extern "C" {
extern u8* gSaveGame;
extern void* gRuntimeState;
void ResetMenuAudio();
void ConfigureConsoleItem(Sprite*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureMenuTab(Control*, Agc*, u16, u16);
void GetNextAlarmTime(const void*, GameTime*);
u8 IsAlarmEnabled(const void*);
void InitializeAlarmMenuLayout(Screen*);
void UpdateAlarmClockHands(Screen*);
void RefreshAlarmToggle(Screen*);
}

namespace AlarmMenu {
Screen::Screen()
    : alarm(gSaveGame + 0x27DDC), selection(0), setting(Field<s32>(gRuntimeState, 0x390)),
      enabled(0), fieldC3D(1), isMorning(1), fieldC40(0x20), fieldC44(0x20), fieldC48(0) {
    fieldC4C = fieldC50 = fieldC54 = 0;
    fieldC58 = 0;
    ResetMenuAudio();
    InitializeAlarmMenuLayout(this);
    UpdateAlarmClockHands(this);
    RefreshAlarmToggle(this);
}

Screen::~Screen() {}
} // namespace AlarmMenu

static inline void SetSprite(Sprite* sprite, u32 key) {
    ConfigureConsoleItem(sprite, &alarmGraphics, frameKeys_Wlp1_3170.entries[key].root,
                frameKeys_Wlp1_3170.entries[key].group, frameKeys_Wlp1_3170.entries[key].frame,
                NULL);
}

static inline void SetControl(Control* control, u32 key) {
    ConfigureMenuTab(control, &alarmGraphics, frameKeys_Wlp1_3170.entries[key].root,
                frameKeys_Wlp1_3170.entries[key].group);
}

extern "C" void InitializeAlarmMenuLayout(Screen* menu) {
    AlarmFrame frame;
    Point position;
    SetSprite(&menu->background, 0);
    menu->background.SetDepth(1000.0f);
    SetSprite(&menu->face, 23);
    frame.Position(1, position);
    menu->face.SetPosition(position);
    menu->face.SetDepth(720.0f);
    SetSprite(&menu->hourHand, 8);
    menu->hourHand.SetPosition(position);
    menu->hourHand.SetDepth(790.0f);
    SetSprite(&menu->minuteHand, 9);
    menu->minuteHand.SetPosition(position);
    menu->minuteHand.SetDepth(795.0f);
    SetSprite(&menu->alarmHand, 10);
    menu->alarmHand.SetPosition(position);
    menu->alarmHand.SetDepth(800.0f);
    SetControl(&menu->panel, 11);
    frame.Position(2, position);
    menu->panel.SetPosition(position);
    menu->panel.SetDepth(1000.0f);
    SetSprite(&menu->am, 13);
    frame.Position(3, position);
    menu->am.SetPosition(position);
    menu->am.SetDepth(900.0f);
    SetSprite(&menu->pm, 14);
    frame.Position(3, position);
    menu->pm.SetPosition(position);
    menu->pm.SetDepth(900.0f);
    SetControl(&menu->first, 15);
    frame.Position(4, position);
    menu->first.SetPosition(position);
    menu->first.SetDepth(900.0f);
    SetControl(&menu->second, 17);
    frame.Position(5, position);
    menu->second.SetPosition(position);
    menu->second.SetDepth(900.0f);
    SetControl(&menu->optionA, 19);
    frame.Position(6, position);
    menu->optionA.SetPosition(position);
    menu->optionA.SetDepth(900.0f);
    SetControl(&menu->optionB, 21);
    frame.Position(7, position);
    menu->optionB.SetPosition(position);
    menu->optionB.SetDepth(900.0f);

    GameTime time;
    if (IsAlarmEnabled(menu->alarm)) {
        GetNextAlarmTime(menu->alarm, &time);
        u32 hour = time.Hour();
        u32 minute = time.Minute();
        if (hour >= 12)
            hour -= 12;
        menu->setting = minute / 12 + hour * 5;
    }
    menu->enabled = IsAlarmEnabled(menu->alarm);
}
#endif
