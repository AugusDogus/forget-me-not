#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Task.h"
#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/CameraPreset.h"
#include "game/SaveGame.h"
#include "sdk/modules.h"
#include "wlp1/SystemScreens.h"
#endif

extern Agc lbl_2_bss_3EC;
extern AgcKeys<9> titleFrames;
extern void* gMessageBank;
#ifdef AWL_HOST
extern SoundManager* gSoundManager;
#else
extern void* gSoundManager;
#endif

namespace TitleScreen {
#ifdef AWL_HOST
typedef ConsoleItem Sprite;
typedef MenuTextLabel Label;
typedef AgcFrame Frame;
#else
struct Point {
    f32 x, y;
};

struct Anchor {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);

    Point position;
    f32 depth;

    Anchor();
    ~Anchor();
};

struct Sprite : Anchor {
    u8 data[0x154 - 0x14];
    virtual void Reserved14();
    virtual void Reserved18();
    virtual void Reserved1C();
    virtual void Reserved20();
    virtual void Reserved24();
    virtual void Reserved28();
    virtual void Reserved2C();
    virtual void Reserved30();
    virtual void Reserved34();
    virtual void SetTarget(const Point&);

    Sprite(Agc* agc = NULL, u16 root = 0, u16 group = 0, u16 frame = 0, void* parent = NULL);
    ~Sprite();
};

struct Label : Anchor {
    u8 data[0x98 - 0x14];

    Label(const void* text = NULL);
    ~Label();
};

struct Screen : Task {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    Sprite logo;
    Sprite subtitle;
    Sprite cursor;
    Label first;
    Label second;
    Anchor options[2];
    void* sound;
    void* scene;
    void* overlay;
    s32 state;
    s32 option;
    s32 idleFrames;
    bool flag5B8;
    s32 field5BC;
    s32 action;
    s32 field5C4;
    s32 selection;
    s32 field5CC;
    s32 field5D0;
};
#endif

extern "C" {
void ResetMenuAudio();
void InitializeTitleScene(Screen*);
void ReleaseTitleScene(Screen*);
void InitializeTitleScreenLayout(Screen*);
void SetMenuLabelText(Label*, const void*);
const void* GetMessageText(void*, s32, s32);
#ifdef AWL_HOST
s32 UpdateTitleScreen(Screen*);
s32 DrawTitleScreenTask();
#endif
}

Screen::Screen()
#ifdef AWL_HOST
    : logo(NULL), subtitle(NULL), cursor(NULL), first(0), second(0), sound(gSoundManager),
      scene(NULL), overlay(NULL), state(0), option(0), idleFrames(0), finished(false) {
#else
    : sound(gSoundManager), scene(NULL), overlay(NULL), state(0), option(0), idleFrames(0),
      flag5B8(false), field5BC(0x20), action(0x20), field5C4(0) {
    selection = field5CC = field5D0 = 0;
#endif
    ResetMenuAudio();
    InitializeTitleScene(this);
    InitializeTitleScreenLayout(this);
}

Screen::~Screen() {
    ReleaseTitleScene(this);
}

#ifdef AWL_HOST
s32 Screen::BeginUpdate(u32) { return UpdateTitleScreen(this); }
s32 Screen::Draw(u32) { return DrawTitleScreenTask(); }
#else
#include "game/AgcElement.h"
#endif

inline void SetSprite(Sprite& sprite, const AgcKey& key) {
    ConfigureConsoleItem(&sprite, &lbl_2_bss_3EC, key.root, key.group, key.frame, NULL);
}

inline void Select(Frame& frame, const AgcKey& key) {
    frame.entry = frame.resource->Frame(key.root, key.group, key.frame);
}

#ifdef AWL_HOST
inline void Position(Frame& frame, ConsoleElement& element, Point& point, s32 offset) {
    point.x = frame.entry->x + offset;
    point.y = frame.entry->y;
    element.SetPosition(&point);
}

inline void Position(Frame& frame, MenuAnchor& anchor, MenuPoint& point, s32 offset) {
#else
inline void Position(Frame& frame, Anchor& anchor, Point& point, s32 offset) {
#endif
    point.x = frame.entry->x + offset;
    point.y = frame.entry->y;
    anchor.SetPosition(point);
}

extern "C" void InitializeTitleScreenLayout(Screen* screen) {
    Frame frame(&lbl_2_bss_3EC);
#ifdef AWL_HOST
    MenuPoint point;
#else
    Point point;
#endif
    void* messages = gMessageBank;
    SetSprite(screen->logo, titleFrames.entries[0]);
    Select(frame, titleFrames.entries[4]);
    Point logoPosition = {0.0f, 0.0f};
    Position(frame, screen->logo, logoPosition, 0);
    screen->logo.SetDepth(16.0f);

    SetSprite(screen->subtitle, titleFrames.entries[1]);
    Select(frame, titleFrames.entries[5]);
    Point subtitlePosition = {0.0f, 0.0f};
    Position(frame, screen->subtitle, subtitlePosition, 0);
    screen->subtitle.SetDepth(16.0f);

    SetMenuLabelText(&screen->first, GetMessageText(messages, 0x41, 0x11));
    Select(frame, titleFrames.entries[2]);
    Point firstPosition = {0.0f, 0.0f};
    Position(frame, screen->first, firstPosition, -20);
    screen->first.SetDepth(16.0f);

    SetMenuLabelText(&screen->second, GetMessageText(messages, 0x41, 0x12));
    Select(frame, titleFrames.entries[3]);
    Point secondPosition = {0.0f, 0.0f};
    Position(frame, screen->second, secondPosition, -20);
    screen->second.SetDepth(16.0f);

    for (int i = 0; i < 2; ++i) {
        Select(frame, titleFrames.entries[6 + i]);
#ifdef AWL_HOST
        MenuPoint optionsPosition = {0.0f, 0.0f};
#else
        Point optionsPosition = {0.0f, 0.0f};
#endif
        Position(frame, screen->options[i], optionsPosition, -20);
    }

    SetSprite(screen->cursor, titleFrames.entries[8]);
    screen->options[screen->option].GetPosition(point);
#ifdef AWL_HOST
    Point cursorPosition = {point.x, point.y};
    screen->cursor.SetTarget(&cursorPosition);
#else
    screen->cursor.SetTarget(point);
#endif
    screen->cursor.SetDepth(16.0f);
}
} // namespace TitleScreen

namespace ConsoleTitle {
#ifdef AWL_HOST
typedef TitleScreen::Screen Menu;
#else
struct Camera {
    u8 data[0x34];
    f32 aspect, fieldOfView;

    f32 AspectRatio() const {
        return aspect;
    }

    f32 FieldOfView() const {
        return fieldOfView;
    }

    u8 rest[0xB4 - 0x3C];
};

struct SceneCamera : Camera, Task {
    SceneCamera();
    virtual ~SceneCamera();
    virtual s32 BeginUpdate(u32);
    virtual void Update();
    u8 data[0x18C - 0x104];
};

struct OverlayCamera : Camera, Task {
    OverlayCamera();
    virtual ~OverlayCamera();
    virtual s32 BeginUpdate(u32);
    virtual void Update();
    u8 data[0x114 - 0x104];
};

struct SaveData : Task {
    SaveData();
    virtual ~SaveData();
    virtual s32 BeginUpdate(u32);
    u8 data[0x2A394 - 0x4C];
};

struct GameState {
    GameState();
    virtual ~GameState();
    u8 data[0x598 - 4];
};

struct Menu {
    u8 data[0x5A4];
    SceneCamera* scene;
    OverlayCamera* overlay;
    s32 state;
    s32 field5B0;
    s32 idleFrames;
    u8 data5B8[8];
    s32 action;
    s32 field5C4;
    s32 selection;
};
#endif

extern "C" {
extern void* gOcclusionManager;
#ifndef AWL_HOST
extern SaveData* gSaveGame;
extern GameState* gRuntimeState;
#endif
extern u32 padCopyStatus[];

void LoadWorldMapResources(s32, s32, s32, s32);
void ReleaseWorldMapResources();
void BuildOcclusionFrustum(void*, f32, f32);
void CreateEnvironmentTasks(DayTimer*, u32);
void DestroyEnvironmentTasks(DayTimer*);
void HandleTitleMenuInput(Menu*, u32, u32);

void InitializeTitleScene(Menu* menu) {
    LoadWorldMapResources(0, 0, 0, 0);
    TaskManager* tasks = gTasks;
    gClock->Set(0, 0, 0, 0, 5, 0, 0);
#ifdef AWL_HOST
    CameraPreset preset;
    menu->scene = AwlCreateFieldView("ConsoleTitle.cpp", 314, &preset);
    menu->overlay = AwlCreatePanView("ConsoleTitle.cpp", 315);
    BuildOcclusionFrustum(gOcclusionManager, preset.fieldOfView, preset.aspect);
    new ("ConsoleTitle.cpp", 319) SaveGame;
    AwlCreateRuntimeState("ConsoleTitle.cpp", 320, 0);
#else
    menu->scene = new ("ConsoleTitle.cpp", 314) SceneCamera;
    menu->overlay = new ("ConsoleTitle.cpp", 315) OverlayCamera;
    BuildOcclusionFrustum(gOcclusionManager, menu->scene->FieldOfView(), menu->scene->AspectRatio());

    new ("ConsoleTitle.cpp", 319) SaveData;
    new ("ConsoleTitle.cpp", 320) GameState;
#endif
    CreateEnvironmentTasks(gDayTimer, 0x1FFF);
    tasks->Register(menu->scene, 0x3002);
    tasks->Register(menu->overlay, 0x3003);
}

void ReleaseTitleScene(Menu* menu) {
    delete menu->scene;
    delete menu->overlay;
    DestroyEnvironmentTasks(gDayTimer);
    delete gSaveGame;
#ifdef AWL_HOST
    AwlDestroyRuntimeState();
#else
    delete gRuntimeState;
#endif
    ReleaseWorldMapResources();
}

s32 UpdateTitleScreenInput(Menu* menu) {
    GameTime* clock = gClock;
    clock->AddSeconds(30);
    if (clock->Day() >= 1) {
        clock->AddDays(-1);
    }
    u32 held = padCopyStatus[2];
    u32 pressed = padCopyStatus[3];
    if (!held) {
        ++menu->idleFrames;
        if (menu->idleFrames >= 2700) {
#ifdef AWL_HOST
            menu->next.mode = 0x20;
            menu->next.arg0 = 3;
#else
            menu->action = 0x20;
            menu->selection = 3;
#endif
            menu->state = 4;
        }
    } else {
        HandleTitleMenuInput(menu, pressed, held);
        menu->idleFrames = 0;
    }
    return 0;
}
}
} // namespace ConsoleTitle
