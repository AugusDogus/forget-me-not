#include "game/Field.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "wlp0/states/SceneBoard.h"
#include "wlp0/states/SceneTomb.h"
#include "game/Task.h"
#include "game/CameraPreset.h"
#include "game/Memory.h"
#include "game/Virtual.h"

// Dolphin stores the bus clock frequency in low memory.
#ifndef AWL_HOST
static const volatile u32* const busClock = reinterpret_cast<const volatile u32*>(0x800000F8);
#endif

extern "C" {
s64 OSGetTime();
void FadeMapSoundVolume(void*, f32, f32);
void TryStartEventById(void*, s32, s32, s32);
extern void* gEventManager;
extern void* gSoundManager;
extern void* gMapSoundListener;
extern SceneController* gSceneController;

#ifdef AWL_HOST
bool IsEventMasterVolumeFading(const void*);
static inline bool Fading() { return IsEventMasterVolumeFading(gSoundManager); }
#else
static inline bool Fading() {
    bool fading = true;
    void* audio = Field<void*>(gSoundManager, 0x4C);
    if (OSGetTime() / ((*busClock / 4) / 1000) - Field<s64>(audio, 0x3C8) >
            Field<u16>(audio, 0x3D0) &&
        OSGetTime() / ((*busClock / 4) / 1000) - Field<s64>(audio, 0x3D8) >
            Field<u16>(audio, 0x3E0)) {
        fading = false;
    }
    return fading;
}
#endif
s32 WaitForTombFadeIn(SceneTomb* self, StateEvent*) {
    if (!gScreenEffects->fade.IsFading() && !Fading()) {
        self->state = 0;
        (self->*sceneTombTable[self->state].enter)();
    }
    return 0;
}

s32 UpdateBoardFadeIn(SceneBoard* self, StateEvent*) {
    if (!gScreenEffects->fade.IsFading() && !Fading()) {
#ifdef AWL_HOST
        self->Enter(0);
#else
        self->state = 0;
        (self->*sceneBoardTable[self->state].enter)();
        Field<s32>(self, 0x1C) = self->state;
#endif
    }
    return 0;
}

s32 FinishTombFadeOut(SceneTomb*, StateEvent*) {
    if (!gScreenEffects->fade.IsFading() && !Fading()) {
        FadeMapSoundVolume(gMapSoundListener, 1.0f, 0.0f);
        gSceneController->Return();
    }
    return 0;
}

s32 UpdateBoardFadeOut(SceneBoard*, StateEvent*) {
    if (!gScreenEffects->fade.IsFading() && !Fading()) {
        FadeMapSoundVolume(gMapSoundListener, 1.0f, 0.0f);
        gSceneController->Return();
        TryStartEventById(gEventManager, 0x18C, 0, 0);
    }
    return 0;
}
}

struct BoardOverlay : Task {
    ~BoardOverlay();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
};

BoardOverlay::~BoardOverlay() {}

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"
#include "game/RuntimeState.h"
#include "sdk/boot.h"
#include "wlp0/BoardDisplay.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/states/MiniStates8036F410.h"
#include "wlp0/states/MiniStates8037A77C.h"

Task* CreateBoardSearchTask();
#else
struct BoardSceneBase : VirtualPrefix<0x14> {
    BoardSceneBase(s32 scene);

    virtual ~BoardSceneBase() {}
};

struct PlayerBase : VirtualPrefix<0x10> {
    virtual ~PlayerBase();
    u8 pad[0x1C];
    u8 transform[0x28];
    Vec direction;
    u8 tail[0xC];
};

struct BoardPlayer : PlayerBase, Task {
    BoardPlayer(s16 initialize, u32 player);
    ~BoardPlayer();
    s32 BeginUpdate(u32);
    u8 data[0x160];
    bool active;
    u8 reserved[0x17];
};

struct BoardGame {
    BoardGame();
    ~BoardGame();
    u8 data[0x2A60];
};

struct BoardDisplay : Task {
    BoardDisplay(bool variant);
    ~BoardDisplay();
    s32 BeginUpdate(u32);
    u8 data[0x20];
    s32 state;
    u8 reserved[0x8EE8];
};

struct BoardControl : Task {
    BoardControl(bool variant);
    ~BoardControl();
    s32 BeginUpdate(u32);
    u8 data[0x18];
};

struct BoardTask : Task {
    BoardTask();
    ~BoardTask();
    s32 BeginUpdate(u32);
    u8 data[0xD7D6C];
};

struct BoardCameraBase : VirtualPrefix<0xB4>, Task {
    BoardCameraBase();
    virtual ~BoardCameraBase();
    s32 BeginUpdate(u32);
};

struct BoardCamera : BoardCameraBase {
    ~BoardCamera();
    u8 data[0xFC];
};

struct BoardScene : BoardSceneBase {
    BoardScene();
    ~BoardScene();
    virtual s32 UpdateBoardScene(StateEvent*);
    virtual void fn_1_401C();
    virtual void fn_1_4020();
    s32 state, previous, resume;
    s32 opponent;
    s32 step;
    s32 field2C;
    BoardDisplay* display;
    BoardGame* game;
    BoardControl* control;
    BoardTask* board;
    BoardPlayer* players[3];
    BoardPlayer* first;
    BoardPlayer* second;
    BoardOverlay* overlay;
    BoardCamera* camera;
    bool variant;
    bool musicReady;
    bool musicStarted;
};
#endif
extern "C" {
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, const Vec*);
void LoadBoardGraphics();
void InitializeBoardGraph();
void FreeBoardGraphics();
s32 PushSoundArchiveGroup(void*, u16, void*);
u16 PopSoundArchiveGroup(void*);
void ResetBoardDisplay(BoardPlay*);
#else
void SetActorPosition(void*, const Vec*);
void LoadBoardGraphics();
void InitializeBoardGraph();
void SetBoardSpriteEnabled(void*, u8);
void ApplyMinigameCameraPreset(void*, const CameraPreset*);
void PushSoundArchiveGroup(void*, s32, s32);
s32 EnterBoardSceneState(BoardScene*, s32);
void FreeBoardGraphics();
void PopSoundArchiveGroup(void*);
extern void* gRuntimeState;
#endif
extern const Vec lbl_1_rodata_E8 = {-2.1f, -1.5f, 0.0f};
extern const Vec lbl_1_rodata_F4 = {2.1f, -1.5f, 0.0f};
extern const Vec lbl_1_rodata_100 = {2.1f, 0.0f, 12.0f};
extern const Vec lbl_1_rodata_10C = {-2.1f, 0.0f, 12.0f};
extern const CameraPreset lbl_1_data_680;
}

#ifdef AWL_HOST
SceneBoard::SceneBoard()
    : Scene(8), state(3), previous(3), resume(0), opponent(gRuntimeState->field540),
      step(0), timer(0), playerFirst(opponent == 0x17), musicReady(false), musicStarted(false) {
    overlay = new ("SceneBoard.cpp", 201) BoardOverlay;
    gTasks->Register(overlay, 0xA000);
    for (u32 i = 0; i < 3; ++i) {
        players[i] = new ("SceneBoard.cpp", 210) MiniOpponent(i);
        gTasks->Register(players[i], 0x3800 + i);
    }
    first = players[playerFirst ? 0 : 1];
    second = players[playerFirst ? 2 : 0];
    SetActorPosition(first, &lbl_1_rodata_E8);
    first->direction = lbl_1_rodata_100;
    first->enabled = true;
    SetActorPosition(second, &lbl_1_rodata_F4);
    second->direction = lbl_1_rodata_10C;
    second->enabled = true;

    LoadBoardGraphics();
    InitializeBoardGraph();
    game = new ("SceneBoard.cpp", 251) Board;
    display = new ("SceneBoard.cpp", 253) BoardPlay(playerFirst);
    gTasks->Register(display, 0xE001);
    display->SetTurn(0);
    camera = new ("SceneBoard.cpp", 258) MinigameView(lbl_1_data_680);
    gTasks->Register(camera, 0x3002);
    tutorial = new ("SceneBoard.cpp", 263) BoardTutorial(playerFirst);
    gTasks->Register(tutorial, 0xD003);
    search = CreateBoardSearchTask();
    gTasks->Register(search, 0xD004);
    PushSoundArchiveGroup(AwlGetSoundArchives(gSoundManager), 0x13, NULL);
    Enter(state);
}

SceneBoard::~SceneBoard() {
    delete search;
    delete tutorial;
    delete camera;
    delete display;
    delete game;
    for (u32 i = 0; i < 3; ++i) delete players[i];
    delete overlay;
    FreeBoardGraphics();
    PopSoundArchiveGroup(AwlGetSoundArchives(gSoundManager));
}

extern "C" s32 UpdateBoardScene(SceneBoard*, StateEvent*);
s32 SceneBoard::Leave() { return UpdateBoardScene(this, NULL); }
#else
BoardScene::BoardScene() : BoardSceneBase(8) {
    state = 3;
    step = 0;
    opponent = Field<s32>(gRuntimeState, 0x540);
    TaskManager* tasks = gTasks;
    overlay = new ("SceneBoard.cpp", 201) BoardOverlay;
    tasks->Register(overlay, 0xA000);
    for (u32 i = 0; i < 3; ++i) {
        players[i] = new ("SceneBoard.cpp", 210) BoardPlayer(1, i);
        players[i]->active = false;
        tasks->Register(players[i], 0x3800 + i);
    }
    switch (opponent) {
    case 0x17:
        variant = true;
        first = players[0];
        second = players[2];
        break;
    case 0x16:
        variant = false;
        first = players[1];
        second = players[0];
        break;
    }
    SetActorPosition(first->transform, &lbl_1_rodata_E8);
    first->direction = lbl_1_rodata_100;
    first->active = true;
    SetActorPosition(second->transform, &lbl_1_rodata_F4);
    second->direction = lbl_1_rodata_10C;
    second->active = true;
    LoadBoardGraphics();
    InitializeBoardGraph();
    game = new ("SceneBoard.cpp", 251) BoardGame;
    display = new ("SceneBoard.cpp", 253) BoardDisplay(variant);
    tasks->Register(display, 0xE001);
    BoardDisplay* layout = display;
    layout->state = 0;
    if (layout->state == 0) {
        SetBoardSpriteEnabled(&Field<u8>(layout, 0x2DC), 0);
    }
    camera = new ("SceneBoard.cpp", 258) BoardCamera;
    tasks->Register(camera, 0x3002);
    ApplyMinigameCameraPreset(camera, &lbl_1_data_680);
    control = new ("SceneBoard.cpp", 263) BoardControl(variant);
    tasks->Register(control, 0xD003);
    board = new ("SceneBoard.cpp", 267) BoardTask;
    tasks->Register(board, 0xD004);
    PushSoundArchiveGroup(Field<void*>(gSoundManager, 0x50), 0x13, 0);
    musicReady = false;
    musicStarted = false;
    EnterBoardSceneState(this, state);
}

BoardScene::~BoardScene() {
    delete board;
    delete control;
    delete camera;
    delete display;
    delete game;
    for (u32 i = 0; i < 3; ++i) {
        delete players[i];
    }
    delete overlay;
    FreeBoardGraphics();
    PopSoundArchiveGroup(Field<void*>(gSoundManager, 0x50));
}
#endif
extern "C" {
void PollBoardMusicReady(SceneBoard*);
void AfterBoardSceneEvent(SceneBoard*);
s32 DispatchBoardSceneEvent(SceneBoard*, StateEvent*);

s32 UpdateBoardScene(SceneBoard* self, StateEvent* event) {
    PollBoardMusicReady(self);
    return DispatchBoardSceneEvent(self, event);
}

s32 DispatchBoardSceneEvent(SceneBoard* self, StateEvent* event) {
    s32 result = (self->*sceneBoardTable[self->state].handlers[0])(event);
    AfterBoardSceneEvent(self);
    return result;
}

void TryOpenMinigameDialogue(s32, s32);
#ifdef AWL_HOST
static inline void ResetBoard() {
    ResetBoardGame(gBoardGame);
    ResetBoardDisplay(gBoardConsole);
    gBoardConsole->SetTurn(0);
}

void OfferBoardTutorial(SceneBoard* self) {
    ResetBoard();
    TryOpenMinigameDialogue(0x16, self->opponent);
    self->step = 0;
}

void BeginBoardMatchIntro(SceneBoard* self) {
    ResetBoard();
    TryOpenMinigameDialogue(self->playerFirst ? 0x2A : 0x17, self->opponent);
    self->step = 0;
}
}
#else
void ResetBoardDisplay(void*);
void ResetBoardGame(void*);
extern u8* gBoardConsole;
extern void* gBoardGame;

static inline void ResetBoard(s32 state) {
    ResetBoardGame(gBoardGame);
    ResetBoardDisplay(gBoardConsole);
    u8* board = gBoardConsole;
    Field<s32>(board, 0x6C) = state;
    if (Field<s32>(board, 0x6C) == 0) {
        SetBoardSpriteEnabled(board + 0x2DC, 0);
    }
}

void OfferBoardTutorial(SceneBoard* self) {
    ResetBoard(0);
    if (Field<bool>(self, 0x5C)) {
        TryOpenMinigameDialogue(0x16, 0x17);
    } else {
        TryOpenMinigameDialogue(0x16, 0x16);
    }
    Field<s32>(self, 0x28) = 0;
}

void BeginBoardMatchIntro(SceneBoard* self) {
    ResetBoard(0);
    if (Field<bool>(self, 0x5C)) {
        TryOpenMinigameDialogue(0x2A, 0x17);
    } else {
        TryOpenMinigameDialogue(0x17, 0x16);
    }
    Field<s32>(self, 0x28) = 0;
}
}
#endif
