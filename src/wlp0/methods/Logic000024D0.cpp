#include "game/DayTimer.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/Task.h"
#include "game/Virtual.h"
#include "wlp0/states/SceneTomb.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "sdk/boot.h"
#include "wlp0/MiniScene.h"
#include "wlp0/states/ObjectSyoMini.h"
#else
struct FieldScene : VirtualPrefix<0x14> {
    FieldScene(s32 scene);

    virtual ~FieldScene() {}
    virtual s32 Update(StateEvent* event);
    virtual void fn_1_401C();
    virtual void fn_1_4020();
};

struct CameraData {
    u8 prefix[0x34];
    f32 rotationX, rotationY;

    f32 Pitch() const {
        return rotationX;
    }

    f32 Yaw() const {
        return rotationY;
    }

    u8 reserved[0x78];
};
struct CameraController;
extern CameraController* gFieldView;

struct CameraController : CameraData, Task, Singleton<CameraController, &gFieldView> {
    CameraController();

    virtual ~CameraController() {}

    s32 BeginUpdate(u32 events);
};

struct MiniCameraTask : CameraController {
    ~MiniCameraTask();
    u8 data[0xFC];
};

struct TombActorBase : VirtualPrefix<0x10> {
    virtual ~TombActorBase();
    u8 body[0x5C];
};

struct TombActor : TombActorBase, Task {
    TombActor(s16 initialize, s32 value);
    ~TombActor();
    s32 BeginUpdate(u32 events);
    u8 data[0x1B8];
};

struct TombPartner : TombActorBase, Task {
    TombPartner(s16 initialize);
    ~TombPartner();
    s32 BeginUpdate(u32 events);
    u8 data[0x164];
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

struct TombScene : FieldScene {
    TombScene();
    ~TombScene();
    s32 Update(StateEvent* event);
    s32 state;
    s32 field1C;
    s32 field20;
    TombActor* actor;
    TombPartner* partner;
    Task* extra;
    MiniCameraTask* camera;
    TimerTask* timer;
    WaitTask* wait;
    MiniTask* overlay;
    bool soundStarted;
    bool flag;
};
#endif
extern "C" {
void LoadWorldMapResources(u32 chapter, u32 season, u32 day, u8 value);
void CreateEnvironmentTasks(DayTimer*, u32);
extern const Vec lbl_1_rodata_88, lbl_1_rodata_94, lbl_1_rodata_AC;
#ifndef AWL_HOST
void SetMinigameCameraLookAt(void*, Vec, Vec, Vec);
#endif
void InitializeShadowManager(void*, s32);
void SetShadowCameraFrustum(void*, f32, f32, f32, f32);
void EnableShadowFog(void*, f32, f32);
#ifdef AWL_HOST
s32 EnterTombSceneState(SceneTomb*, s32);
s32 UpdateTombScene(SceneTomb*, StateEvent*);
s32 PushSoundArchiveGroup(void*, u16, void*);
u16 PopSoundArchiveGroup(void*);
#else
s32 EnterTombSceneState(TombScene*, s32);
void PushSoundArchiveGroup(void*, s32, s32);
#endif
void DestroyEnvironmentTasks(DayTimer*);
#ifndef AWL_HOST
void PopSoundArchiveGroup(void*);
void DestroyEffectManager(void*, s32);
#endif
void ReleaseShadowResources(void*);
void ReleaseWorldMapResources();
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gShadowManager;
extern void* gSoundManager;
extern void* gEffectManager;
}

#ifdef AWL_HOST
s32 SceneTomb::Leave() { return UpdateTombScene(this, NULL); }

SceneTomb::SceneTomb()
    : Scene(7), state(10), score(0), strokes(0), ghost(NULL), musicReady(false), musicStarted(false) {
    TaskManager* tasks = gTasks;
    const u8 value = gSaveGame->facility0;
#else
TombScene::TombScene() : FieldScene(7) {
    state = 10;
    extra = NULL;
    TaskManager* tasks = gTasks;
    u8 value = gSaveGame[0x299A4];
#endif
    GameClock* clock = gClock;
    LoadWorldMapResources(clock->Chapter(), clock->Season(), clock->Day(), value);
    gMapWorld->LoadField();
    CreateEnvironmentTasks(gDayTimer, 0xFFF);
#ifdef AWL_HOST
    camera = new ("SceneTomb.cpp", 172) MinigameView(lbl_1_rodata_88, lbl_1_rodata_94, lbl_1_rodata_AC);
    tasks->Register(camera, 0x3002);
    InitializeShadowManager(gShadowManager, 0);
    SetShadowCameraFrustum(gShadowManager, camera->settings.fieldOfView, camera->settings.aspect, 1.0f, 30.0f);
    EnableShadowFog(gShadowManager, 25.0f, 30.0f);
    actor = new ("SceneTomb.cpp", 196) SyoMini(50);
    tasks->Register(actor, 0x3801);
    partner = new ("SceneTomb.cpp", 200) MiniGuide;
    tasks->Register(partner, 0x3802);
#else
    camera = new ("SceneTomb.cpp", 172) MiniCameraTask;
    tasks->Register(camera, 0x3002);
    SetMinigameCameraLookAt(camera, lbl_1_rodata_88, lbl_1_rodata_94, lbl_1_rodata_AC);
    InitializeShadowManager(gShadowManager, 0);
    SetShadowCameraFrustum(gShadowManager, camera->Yaw(), camera->Pitch(), 1.0f, 30.0f);
    EnableShadowFog(gShadowManager, 25.0f, 30.0f);
    actor = new ("SceneTomb.cpp", 196) TombActor(1, 50);
    tasks->Register(actor, 0x3801);
    partner = new ("SceneTomb.cpp", 200) TombPartner(1);
    tasks->Register(partner, 0x3802);
#endif
    timer = new ("SceneTomb.cpp", 204) TimerTask(60, 1);
    tasks->Register(timer, 0xD002);
    wait = new ("SceneTomb.cpp", 206) WaitTask;
    tasks->Register(wait, 0xD003);
#ifdef AWL_HOST
    effects = AwlCreateWorldEffects();
#else
    new ("SceneTomb.cpp", 210) MiniResource;
#endif
    overlay = new ("SceneTomb.cpp", 213) MiniTask;
    tasks->Register(overlay, 0xD004);
    EnterTombSceneState(this, state);
#ifdef AWL_HOST
    PushSoundArchiveGroup(AwlGetSoundArchives(gSoundManager), 0x12, NULL);
}

SceneTomb::~SceneTomb() {
    gMapWorld->Release();
    DestroyEnvironmentTasks(gDayTimer);
    PopSoundArchiveGroup(AwlGetSoundArchives(gSoundManager));
#else
    PushSoundArchiveGroup(Field<void*>(gSoundManager, 0x50), 0x12, 0);
    field1C = 0;
    field20 = 0;
    soundStarted = false;
    flag = false;
}

TombScene::~TombScene() {
    gMapWorld->Release();
    DestroyEnvironmentTasks(gDayTimer);
    PopSoundArchiveGroup(Field<void*>(gSoundManager, 0x50));
#endif
    delete actor;
    delete partner;
    delete camera;
    delete timer;
    delete wait;
    delete overlay;
#ifdef AWL_HOST
    delete ghost;
    AwlDestroyWorldEffects(effects);
#else
    delete extra;
    DestroyEffectManager(gEffectManager, 1);
#endif
    ReleaseShadowResources(gShadowManager);
    ReleaseWorldMapResources();
}

extern "C" {
s32 DispatchTombSceneEvent(SceneTomb*, StateEvent*);
void PollTombMusicReady(SceneTomb*);

s32 UpdateTombScene(SceneTomb* self, StateEvent* event) {
    PollTombMusicReady(self);
    return DispatchTombSceneEvent(self, event);
}

void TryOpenMinigameDialogue(s32, s32);
bool IsMinigameDialogueIdle();
void EnterTombActionState(void*, s32);

void ShowTombScoreDialogue(SceneTomb* self) {
#ifdef AWL_HOST
    u32 score = self->score;
#else
    u32 score = Field<u32>(self, 0x1C);
#endif
    if (score <= 15) {
        TryOpenMinigameDialogue(3, 0x11);
    } else if (score > 15 && score <= 30) {
        TryOpenMinigameDialogue(4, 0x11);
    } else if (score > 30 && score <= 49) {
        TryOpenMinigameDialogue(5, 0x11);
    } else if (score >= 50) {
        TryOpenMinigameDialogue(6, 0x11);
    }
}

#ifdef AWL_HOST
s32 UpdateTombTimeoutAction(SceneTomb* self, StateEvent*) {
    MiniGhost* ghost = self->ghost;
    if (ghost->state == 0) EnterTombSceneState(self, 4);
    if (ghost->state == 3) {
        if (self->score < 50) {
            TryOpenMinigameDialogue(self->score <= 15 ? 8 : self->score <= 30 ? 9 : 10, 0x12);
        }
        EnterTombActionState(ghost, 4);
    }
    if (ghost->state == 4 && IsMinigameDialogueIdle()) {
        EnterTombActionState(ghost, 2);
    }
    return 0;
}

static void StartAction(SceneTomb* self, s32 line) {
    if (!self->ghost) {
        self->ghost = new ("SceneTomb.cpp", line) MiniGhost;
        gTasks->Register(self->ghost, 0x3802);
    }
    PSVECSubtract(&self->ghost->position, &self->actor->position, &self->actor->drawDirection);
    self->actor->direction = self->actor->drawDirection;
    EnterTombActionState(self->ghost, 1);
}

void StartTombSuccessAction(SceneTomb* self) { StartAction(self, 556); }
void StartTombTimeoutAction(SceneTomb* self) { StartAction(self, 595); }
}
#else
s32 UpdateTombTimeoutAction(SceneTomb* self, StateEvent*) {
    if (Field<s32>(Field<void*>(self, 0x2C), 0x4C) == 0) {
        self->state = 4;
        (self->*sceneTombTable[self->state].enter)();
    }
    if (Field<s32>(Field<void*>(self, 0x2C), 0x4C) == 3) {
        u32 score = Field<u32>(self, 0x1C);
        if (score <= 15) {
            TryOpenMinigameDialogue(8, 0x12);
        } else if (score > 15 && score <= 30) {
            TryOpenMinigameDialogue(9, 0x12);
        } else if (score > 30 && score <= 49) {
            TryOpenMinigameDialogue(10, 0x12);
        }
        EnterTombActionState(Field<void*>(self, 0x2C), 4);
    }
    if (Field<s32>(Field<void*>(self, 0x2C), 0x4C) == 4 && IsMinigameDialogueIdle()) {
        EnterTombActionState(Field<void*>(self, 0x2C), 2);
    }
    return 0;
}
}

struct TombAction : Task {
    TombAction();
    s32 BeginUpdate(u32);
    u8 data[0x8C];
};

extern "C" void EnterTombActionState(void*, s32);

static inline void Direction(Vec to, Vec from, Vec* result) {
    PSVECSubtract(&to, &from, result);
}

static inline void StartAction(SceneTomb* self, s32 line) {
    if (!Field<TombAction*>(self, 0x2C)) {
        Field<TombAction*>(self, 0x2C) = new ("SceneTomb.cpp", line) TombAction;
        gTasks->Register(Field<TombAction*>(self, 0x2C), 0x3802);
    }
    Vec direction;
    Direction(Field<Vec>(Field<TombAction*>(self, 0x2C), 0x54),
              Field<Vec>(Field<void*>(self, 0x24), 0x4C), &direction);
    void* actor = Field<void*>(self, 0x24);
    Field<Vec>(actor, 0x23C) = direction;
    Field<Vec>(actor, 0x58) = Field<Vec>(actor, 0x23C);
    EnterTombActionState(Field<TombAction*>(self, 0x2C), 1);
}

extern "C" void StartTombSuccessAction(SceneTomb* self) {
    StartAction(self, 556);
}

extern "C" void StartTombTimeoutAction(SceneTomb* self) {
    StartAction(self, 595);
}
#endif
