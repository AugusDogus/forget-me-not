#include "game/FacilityFlags.h"
#include "game/Agc.h"
#include "game/Task.h"
#include "game/CameraPreset.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#include "game/Virtual.h"

inline FacilityFlag::~FacilityFlag() {}

#ifndef AWL_HOST
struct BoardEntry;

struct ConsoleBoard {
    AgcGroup group;
    AgcAnimation animation;
    const BoardEntry* entry;
    f32 depth;
    bool enabled;
};

struct BoardTile : ConsoleBoard {
    ~BoardTile();
    u8 data[0xC];
};

struct BoardStackBase : ConsoleBoard {
    u8 data[0xC];
};

struct BoardStack : BoardStackBase {
    ~BoardStack();
    BoardTile tiles[3];
    bool enabled;
};

struct BoardCells {
    BoardStack cells[54];
    u32 count;
};

struct BoardTextBase {
    virtual ~BoardTextBase() {}
};

struct BoardText : BoardTextBase {
    virtual ~BoardText() {}

    u8 data[0x50];
};

struct BoardScore : ConsoleBoard {
    BoardText text;
    u32 colors[2];
    u8 previous[2];
    u8 current[2];
};

struct BoardLabel : ConsoleBoard {};

struct BoardDisplay;
extern "C" BoardDisplay* gBoardConsole;

struct BoardDisplay : Task, Singleton<BoardDisplay, &gBoardConsole> {
    BoardDisplay(bool variant);
    ~BoardDisplay();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    u8 data[0x68];
    BoardLabel first;
    BoardLabel second;
    BoardScore score;
    BoardStackBase cursor;
    BoardCells grid;
    BoardLabel marker;
    u32 reserved;
};

BoardDisplay::~BoardDisplay() {}

BoardStack::~BoardStack() {}

BoardTile::~BoardTile() {}
#endif
#ifndef AWL_HOST
struct BoardMove : ListNode<BoardMove> {
    ~BoardMove();
    u8 data[0xC];
};

struct BoardPair : ListNode<BoardPair> {
    ~BoardPair();
    u8 data[0x10];
};

template <class T> struct BoardList : IntrusiveList<T> {
    ~BoardList() {}

    u32 data[2];
};

template <class T, u32 N> struct BoardPool {
    T items[N];
    u32 count;
};

struct BoardTask;
extern "C" BoardTask* gBoardSearch;

struct BoardTask : Task, Singleton<BoardTask, &gBoardSearch> {
    BoardTask();
    ~BoardTask();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    u8 data[0x4C];
    BoardList<BoardMove> moves;
    BoardPool<BoardMove, 90> movePool;
    u32 moveCount;
    BoardList<BoardMove> replies;
    BoardPool<BoardMove, 90> replyPool;
    u32 replyCount;
    BoardList<BoardPair> pairs;
    BoardPool<BoardPair, 8100> pairPool;
    u32 pairCount;
    BoardList<BoardPair> candidates;
    BoardPool<BoardPair, 8100> candidatePool;
    u32 candidateCount;
    BoardList<BoardPair> results;
    BoardPool<BoardPair, 8100> resultPool;
    BoardPool<BoardMove, 90> remaining;
    BoardList<BoardMove> first, second, third, fourth, fifth;
};

BoardTask::~BoardTask() {}
#endif

#ifdef AWL_HOST
#include "game/RoomObjects.h"
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "sdk/boot.h"
#include "wlp0/MiniCostume.h"
#include "wlp0/MiniScene.h"
#include "wlp0/states/SceneDrink.h"

extern "C" {
extern const Vec drinkPlayerPosition, drinkPartnerPosition;
extern CameraPreset drinkCamera;
s32 SetActorPosition(ItemGroup59*, const Vec*);
s32 PushSoundArchiveGroup(void*, u16, void*);
s32 EnterDrinkSceneState(SceneDrink*, s32);
}

SceneDrink::SceneDrink()
    : Scene(9), state(8), step(0), opponent(gRuntimeState->field540), scores(),
      variant(opponent == 14 ? 0 : opponent == 26 ? 1 : 2), mode(0),
      musicReady(false), musicStarted(false) {
    pieces = new ("SceneDrink.cpp", 225) RoomPieces;
    room = new ("SceneDrink.cpp", 226) RoomObject;
    room->Load(22);
    FindRoomObjectById(pieces, 0xE1)->flags[RoomPiece::Visible].Clear();
    gTasks->Register(room, 0xA000);

    actors[0] = new ("SceneDrink.cpp", 242) DrinkPlayer(0);
    actors[1] = new ("SceneDrink.cpp", 252) DrinkPlayer(variant + 1);
    SetActorPosition(actors[0], &drinkPlayerPosition);
    SetActorPosition(actors[1], &drinkPartnerPosition);
    const Vec facing = {-1.0f, 0.0f, 0.0f};
    for (u32 i = 0; i < 2; ++i) {
        gTasks->Register(actors[i], 0x3801 + i);
        actors[i]->direction = facing;
    }

    host = new ("SceneDrink.cpp", 276) DrinkGuide;
    gTasks->Register(host, 0x3803);
    camera = new ("SceneDrink.cpp", 286) MinigameView(drinkCamera);
    gTasks->Register(camera, 0x3002);
    timer = new ("SceneDrink.cpp", 297) TimerTask(60, 1);
    gTasks->Register(timer, 0xD002);
    wait = new ("SceneDrink.cpp", 301) WaitTask;
    gTasks->Register(wait, 0xD003);
    effects = AwlCreateWorldEffects();
    overlay = new ("SceneDrink.cpp", 308) MiniTask;
    gTasks->Register(overlay, 0xD004);
    PushSoundArchiveGroup(AwlGetSoundArchives(gSoundManager), 0x13, NULL);
    EnterDrinkSceneState(this, state);
}
#else
struct DrinkSceneBase : VirtualPrefix<0x14> {
    DrinkSceneBase(s32 scene);

    virtual ~DrinkSceneBase() {}
};

#ifndef AWL_HOST
struct RoomPieces {
    RoomPieces();
    u8 data[0x2C];
};
#endif

struct DrinkRoom : Task {
    DrinkRoom();
    ~DrinkRoom();
    s32 BeginUpdate(u32);
    u8 data[0xB8];
};

struct DrinkActorBase : VirtualPrefix<0x10> {
    virtual ~DrinkActorBase();
    u8 data[0x1C];
    u8 transform[0x28];
    Vec direction;
    u8 reserved[0xC];
};

struct DrinkActor : DrinkActorBase, Task {
    DrinkActor(s16 initialize, s32 character);
    ~DrinkActor();
    s32 BeginUpdate(u32);
    u8 data[0x19C];
};

struct DrinkHost : DrinkActorBase, Task {
    DrinkHost(s16 initialize);
    ~DrinkHost();
    s32 BeginUpdate(u32);
    u8 data[0x174];
};

struct DrinkCameraBase : VirtualPrefix<0xB4>, Task {
    DrinkCameraBase();
    virtual ~DrinkCameraBase();
    s32 BeginUpdate(u32);
};

struct DrinkCamera : DrinkCameraBase {
    ~DrinkCamera();
    u8 data[0xFC];
};

struct TimerTask : Task {
    TimerTask(u32 duration, s32 format);
    ~TimerTask();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    u8 data[0x7C];
};

struct WaitTask : Task {
    WaitTask();
    ~WaitTask();
    s32 BeginUpdate(u32 events);
    u8 data[0x3C];
};

struct MiniTask : Task {
    MiniTask() : active(false) {}

    ~MiniTask();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    bool active;
};

struct MiniResource {
    MiniResource();
    u8 data[0x18];
};

struct DrinkScene : DrinkSceneBase {
    DrinkScene();
    ~DrinkScene();
    s32 state;
    s32 step;
    s32 opponent;
    DrinkActor* player;
    DrinkActor* partner;
    DrinkHost* host;
    Task* extra;
    DrinkRoom* room;
    TimerTask* timer;
    WaitTask* wait;
    MiniTask* overlay;
    DrinkCamera* camera;
    u8 data[0x48];
    u8 field90[0xC];
    u8 field9C[0x18];
    u8 variant;
    bool active;
    bool musicReady;
    bool musicStarted;
};

extern "C" {
void* memset(void*, int, size_t);
extern void* gRuntimeState;
extern void* gSoundManager;
extern const Vec drinkPlayerPosition, lbl_1_rodata_15C, drinkHostPosition;
extern const CameraPreset lbl_1_data_B10;
void LoadMinigameRoomResources(DrinkRoom*, s32);
FacilityFlag GetRoomPieceFlag(PackedArray*, u32);
void SetActorPosition(void*, const Vec*);
void ApplyMinigameCameraPreset(DrinkCamera*, const CameraPreset*);
void PushSoundArchiveGroup(void*, s32, s32);
s32 EnterDrinkSceneState(DrinkScene*, s32);
}

DrinkScene::DrinkScene() : DrinkSceneBase(9) {
    state = 8;
    step = 0;
    opponent = Field<s32>(gRuntimeState, 0x540);
    memset(data, 0, sizeof(data));
    memset(field90, 0, sizeof(field90));
    memset(field9C, 0, sizeof(field9C));
    TaskManager* tasks = gTasks;
    RoomPieces* pieces = new ("SceneDrink.cpp", 225) RoomPieces;
    room = new ("SceneDrink.cpp", 226) DrinkRoom;
    LoadMinigameRoomResources(room, 0x16);
    GetRoomPieceFlag(&FindRoomObjectById(pieces, 0xE1)->flags, FacilityActor::Visible) = 0;
    tasks->Register(room, 0xA000);

    player = new ("SceneDrink.cpp", 242) DrinkActor(1, 0);
    tasks->Register(player, 0x3801);
    SetActorPosition(player->transform, &drinkPlayerPosition);
    DrinkActorBase* playerActor = player;
    Vec playerDirection = {-1.0f, 0.0f, 0.0f};
    CopyVector(&playerActor->direction, &playerDirection);
    switch (opponent) {
    case 0xE:
        partner = new ("SceneDrink.cpp", 252) DrinkActor(1, 1);
        variant = 0;
        break;
    case 0x1A:
        partner = new ("SceneDrink.cpp", 256) DrinkActor(1, 2);
        variant = 1;
        break;
    case 0xD:
        partner = new ("SceneDrink.cpp", 260) DrinkActor(1, 3);
        variant = 2;
        break;
    }
    active = false;
    tasks->Register(partner, 0x3802);
    SetActorPosition(partner->transform, &lbl_1_rodata_15C);
    DrinkActorBase* partnerActor = partner;
    Vec partnerDirection = {-1.0f, 0.0f, 0.0f};
    CopyVector(&partnerActor->direction, &partnerDirection);

    host = new ("SceneDrink.cpp", 276) DrinkHost(1);
    tasks->Register(host, 0x3803);
    SetActorPosition(host->transform, &drinkHostPosition);
    DrinkActorBase* hostActor = host;
    Vec toPlayer;
    toPlayer.x = drinkPlayerPosition.x - drinkHostPosition.x;
    toPlayer.y = drinkPlayerPosition.y - drinkHostPosition.y;
    toPlayer.z = drinkPlayerPosition.z - drinkHostPosition.z;
    CopyVector(&hostActor->direction, &toPlayer);

    camera = new ("SceneDrink.cpp", 286) DrinkCamera;
    tasks->Register(camera, 0x3002);
    ApplyMinigameCameraPreset(camera, &lbl_1_data_B10);
    timer = new ("SceneDrink.cpp", 297) TimerTask(60, 1);
    tasks->Register(timer, 0xD002);
    wait = new ("SceneDrink.cpp", 301) WaitTask;
    tasks->Register(wait, 0xD003);
    new ("SceneDrink.cpp", 305) MiniResource;
    overlay = new ("SceneDrink.cpp", 308) MiniTask;
    tasks->Register(overlay, 0xD004);
    PushSoundArchiveGroup(Field<void*>(gSoundManager, 0x50), 0x13, 0);
    musicReady = false;
    musicStarted = false;
    EnterDrinkSceneState(this, state);
}
#endif
