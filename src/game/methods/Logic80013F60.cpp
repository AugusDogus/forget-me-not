#include "game/Field.h"
#include "game/FieldTask.inl"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Scene.h"
#include "game/Memory.h"
#include "game/Debug.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/DayTimer.h"
#include "game/Screen.h"
#include "game/ScreenEffect.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldView.h"
#include "game/MotionActor.h"
#include "game/PetController.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/WildlifeTask.h"
#include "sdk/boot.h"
#include "sdk/pets.h"
#include "sdk/world.h"
#endif
#include "game/Directions.h"

#ifdef AWL_HOST
typedef Scene SceneState;
#else
struct SceneState {
    s32 id;
    u32 state;
    void (SceneState::*callback)();

    SceneState(s32 id);
    void WaitForFade();

    virtual ~SceneState() {}

    virtual s32 Update();
    virtual void Draw();
    virtual void Reset();
};

inline s32 SceneState::Update() {
    return 0;
}
#endif

// The direction table shares the scene data pool with its first callback and diagnostics.
static Vec directions[4] = {};

#ifndef AWL_HOST
struct CameraData {
    u8 data[0x34];
    f32 aspect;
    f32 fov;
    f32 depth;
    u8 fields[0xB4 - 0x40];
};

struct CameraBase : CameraData, Task {
    virtual ~CameraBase();
};

struct WorldCamera : CameraBase {
    u8 data[0x18C - sizeof(CameraBase)];
    virtual ~WorldCamera();
    WorldCamera();
    s32 BeginUpdate(u32);
};

template <u32 Size> struct WorldObject {
    u8 data[Size];
    WorldObject();
    ~WorldObject();
};

template <u32 Size> struct WorldTask : Task {
    u8 fields[Size - 0x4C];
    virtual ~WorldTask();
    WorldTask();
    s32 BeginUpdate(u32);
};

struct WorldTarget {
    virtual ~WorldTarget();
};

struct WorldActorBase : WorldTarget {
    s32 id;
    s32 type;
    s32 group;
};

struct WorldActor : ListNode<WorldActor>, virtual WorldActorBase {
    u8 actorData[0x70 - 0x18];
};

template <u32 Size> struct ActorTask : WorldActor, Task {
    u8 fields[Size - 0xD0];
    virtual ~ActorTask();
    ActorTask();
    ActorTask(s32, s32);
    ActorTask(s32, s32, bool, bool);
    s32 BeginUpdate(u32);
};

struct WorldController : Task {
    ActorTask<0x2B0>* active;
    u8 data[12];
    virtual ~WorldController();
    WorldController();
    s32 BeginUpdate(u32);
};
#endif

struct WorldScene : SceneState {
#ifdef AWL_HOST
    FieldView* camera;
    EffectManager* field1C;
    MapItemObjectManager* field20;
    Task* field24;
    Task* timer;
#else
    WorldCamera* camera;
    WorldObject<0x18>* field1C;
    WorldObject<0xC8>* field20;
    ActorTask<0x15CC>* field24;
    void* field28;
    ActorTask<0xD8>* timer;
#endif
    FieldActor<77>* actor77;
    FieldActor<78>* actor78;
    FieldActor<79>* actor79;
    FieldActor80* actor80;
#ifdef AWL_HOST
    WildlifeTask* controller;
    Task* activeActor;
    Task* fishing;
    FishingSession* field4C;
#else
    WorldController* controller;
    ActorTask<0x2B0>* activeActor;
    WorldTask<0x94>* fishing;
    WorldTask<0x50>* field4C;
#endif

    WorldScene(u32 flags);
    ~WorldScene();
#ifdef AWL_HOST
    s32 Leave();
    void EndFrame(u32 events);
#else
    s32 Update();
    void Reset();
#endif
};

#ifndef AWL_HOST
struct WorldState {
    u8 data[0x3F8];
    s32 actor;
    ActorTask<0x224>* field3FC;
    ActorTask<0x21C>* field400;

    s32 GetActor() const {
        return actor;
    }
};

struct SavedWorld {
    u8 fields[0x299A4];
    bool active;

    bool IsActive() const {
        return active;
    }
};
#endif

extern "C" {
#ifndef AWL_HOST
extern WorldState* gRuntimeState;
extern SavedWorld* gSaveGame;
extern void* gEventManager;
extern void* gMapSoundListener;
void SetMapSoundRoom(void*, bool);
#else
struct MapSoundListener;
extern MapSoundListener* gMapSoundListener;
void SetMapSoundRoom(MapSoundListener*, s32);
void EndWorldSceneFrame(Scene*, u32);
s32 UpdateWorldScene();
#endif
extern void* gEraseManager;
extern void* gShadowManager;
extern void* gOcclusionManager;
extern void* gSoundManager;
extern SceneController* gSceneController;
extern void* gCropField;
static const Vec actor80Position = {177.25f, 0.0f, 137.09f};

void LoadWorldMapResources(u32, u32, u32, bool);
void QueueBarnAnimalPalettes();
void UpdateBarnAnimalModelForms();
void LoadPendingLivestockPalettes();
void LoadWildlifeResources();
void LoadWorldMapCharacterVariants();
bool HasSavedPet();
void GetPetActorAndModelIds(s32*, s32*, bool, s32);
bool HasSavedDog();
void GetSavedDogIds(s32*, s32*);
void LoadSavedDogResources();
s32 GetWildlifeActorId(s32);
void InitializeEraseManager(void*, f32, f32, f32);
void InitializeShadowManager(void*, s32);
void SetShadowCameraFrustum(void*, f32, f32, f32, f32);
void EnableShadowFog(void*, f32, f32);
void BuildOcclusionFrustum(void*, f32, f32);
void SetOcclusionActive(void*, bool);
void SpawnRoomMapItems(void*);
void SpawnRoomMapDrops(void*);
void AttachCropPlotCollisions(void*);
void CreateEnvironmentTasks(DayTimer*, s32);
bool TryStartMatchingEvent(void*, s32, s32, s32);
#ifdef AWL_HOST
void SetMusicAndEffectsVolume(void*, s32, s32);
#else
void SetMusicAndEffectsVolume(s32, s32, s32);
#endif

void FinishResidentActionsForSceneExit(RoomActors*);
void DetachCropPlotCollisions(void*);
void RequestMapItemDespawn(void*);
void ReleaseSavedDogResources();
void DestroyEnvironmentTasks(DayTimer*);
void ReleaseEraseManager(void*);
void ReleaseShadowResources(void*);
void ReleaseWildlifeResources();
void ReleaseWorldMapCharacterVariants();
void ReleaseWorldMapResources();
}

#ifdef AWL_HOST
Scene* AwlCreateWorldScene(u32 events) {
    return new ("SystemTask.cpp", 0x212) WorldScene(events);
}

s32 WorldScene::Leave() { return UpdateWorldScene(); }
void WorldScene::EndFrame(u32 events) { EndWorldSceneFrame(this, events); }
#else
static inline bool Idle(void* events) {
    return Field<s32>(events, 0x680) == -1 && Field<s32>(events, 0x58C) == 0;
}
#endif

WorldScene::WorldScene(u32 flags) : SceneState(4) {
    TaskManager* tasks = gTasks;
    void* events = gEventManager;
    switch (gWeather->State()) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        break;
    default:
        GameDebugReport("SceneWorldMap.cpp", 73, "invalid weather %d", gWeather->State());
        break;
    }

    GameClock* const clock = gClock;
#ifdef AWL_HOST
    LoadWorldMapResources(clock->Chapter(), clock->Season(), clock->Day(), gSaveGame->facility0);
#else
    LoadWorldMapResources(clock->Chapter(), clock->Season(), clock->Day(), gSaveGame->IsActive());
#endif
    gScreen->SetClearColor(128, 128, 128, 255);
    if (flags & 0x100) {
        QueueBarnAnimalPalettes();
        UpdateBarnAnimalModelForms();
        LoadPendingLivestockPalettes();
    }
    LoadWildlifeResources();
    LoadWorldMapCharacterVariants();
    gMapWorld->LoadField();
#ifdef AWL_HOST
    fishing = AwlCreateFishingManager();
    camera = new ("SceneWorldMap.cpp", 109) FieldView;
    field1C = AwlCreateWorldEffects();
#else
    fishing = new ("SceneWorldMap.cpp", 107) WorldTask<0x94>;
    camera = new ("SceneWorldMap.cpp", 109) WorldCamera;
    field1C = new ("SceneWorldMap.cpp", 110) WorldObject<0x18>;
#endif

    if (HasSavedPet()) {
        s32 id, actor;
        GetPetActorAndModelIds(&id, &actor, true, 0);
#ifdef AWL_HOST
        PetController* task = new ("SceneWorldMap.cpp", 119) PetController(id, actor, true, 0);
        tasks->Register(task, 0xB000);
        AwlActivePet() = task;
#else
        ActorTask<0x21C>* task =
            new ("SceneWorldMap.cpp", 119) ActorTask<0x21C>(id, actor, true, false);
        tasks->Register(task, 0xB000);
        gRuntimeState->field400 = task;
#endif
    }
    if (HasSavedDog()) {
        s32 id, actor;
        GetSavedDogIds(&id, &actor);
        LoadSavedDogResources();
#ifdef AWL_HOST
        MotionActor* task = new ("SceneWorldMap.cpp", 130) MotionActor(id, actor);
#else
        ActorTask<0x224>* task = new ("SceneWorldMap.cpp", 130) ActorTask<0x224>(id, actor);
#endif
        tasks->Register(task, 0xB000);
        gRuntimeState->field3FC = task;
    }

#ifdef AWL_HOST
    field24 = AwlCreateWorldPlayer();
    field20 = AwlCreateWorldItems();
    timer = AwlCreateWorldTimer();
#else
    field24 = new ("SceneWorldMap.cpp", 135) ActorTask<0x15CC>;
    field20 = new ("SceneWorldMap.cpp", 136) WorldObject<0xC8>;
    timer = new ("SceneWorldMap.cpp", 137) ActorTask<0xD8>;
#endif
    actor77 = new ("SceneWorldMap.cpp", 138) FieldActor<77>;
    actor78 = new ("SceneWorldMap.cpp", 139) FieldActor<78>;
    actor79 = new ("SceneWorldMap.cpp", 140) FieldActor<79>;
    actor80 = new ("SceneWorldMap.cpp", 141) FieldActor80(actor80Position, axisEast, 1.76f, 0.37f);
#ifdef AWL_HOST
    controller = new ("SceneWorldMap.cpp", 142) WildlifeTask;
    field4C = new ("SceneWorldMap.cpp", 144) FishingSession;
    s32 actor = gRuntimeState->field3F8;
    activeActor = controller->CreateActor(actor, GetWildlifeActorId(actor));

    f32 fov = camera->settings.fieldOfView;
    f32 aspect = camera->settings.aspect;
    InitializeEraseManager(gEraseManager, fov, aspect, camera->settings.nearPlane);
#else
    controller = new ("SceneWorldMap.cpp", 142) WorldController;
    field4C = new ("SceneWorldMap.cpp", 144) WorldTask<0x50>;
    s32 actor = gRuntimeState->GetActor();
    activeActor = new ("SceneWorldMap.cpp", 148) ActorTask<0x2B0>(actor, GetWildlifeActorId(actor));
    controller->active = activeActor;

    f32 fov = camera->fov;
    f32 aspect = camera->aspect;
    InitializeEraseManager(gEraseManager, fov, aspect, camera->depth);
#endif
    InitializeShadowManager(gShadowManager, 0);
    SetShadowCameraFrustum(gShadowManager, fov, aspect, 1.0f, 30.0f);
    EnableShadowFog(gShadowManager, 25.0f, 30.0f);
    BuildOcclusionFrustum(gOcclusionManager, fov, aspect);
    SetOcclusionActive(gOcclusionManager, true);
    SpawnRoomMapItems(field20);
    SpawnRoomMapDrops(field20);

    tasks->Register(camera, 0x3002);
    tasks->Register(field24, 0x5001);
    tasks->Register(timer, 0xD000);
    tasks->Register(actor77, 0xD000);
    tasks->Register(actor78, 0xD000);
    tasks->Register(actor79, 0xD000);
    tasks->Register(actor80, 0xD000);
    tasks->Register(controller, 0xB000);
    tasks->Register(fishing, 0xD000);
    tasks->Register(field4C, 0xD000);
    tasks->Register(activeActor, 0xB000);
    AttachCropPlotCollisions(gCropField);
    CreateEnvironmentTasks(gDayTimer, 0xFFF);
#ifdef AWL_HOST
    SetMapSoundRoom(gMapSoundListener, 1);
#else
    SetMapSoundRoom(gMapSoundListener, true);
#endif

    SceneController* scene = gSceneController;
    switch (scene->lastScene) {
    case 4:
    case 6:
        if (scene->flag) {
            TryStartMatchingEvent(events, 1, scene->lastMode, scene->currentMode);
        }
        break;
    case 28:
    case 30:
        TryStartMatchingEvent(events, 6, 0, 0);
        break;
    case 29:
        TryStartMatchingEvent(events, 6, 1, 0);
        break;
    }

#ifdef AWL_HOST
    if (gEventManager->script.Idle()) {
#else
    if (Idle(events)) {
#endif
        GXColor black = {0, 0, 0, 255};
        GXColor clear = {0, 0, 0, 0};
        gScreenEffects->fade.Start(black, clear, 1.0f, false, false);
#ifdef AWL_HOST
        SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 127, 200);
#else
        SetMusicAndEffectsVolume(Field<s32>(gSoundManager, 0x4C), 127, 200);
#endif
        gClock->running = false;
        callback = &SceneState::WaitForFade;
    }
}

WorldScene::~WorldScene() {
    FinishResidentActionsForSceneExit(roomActors);
    DetachCropPlotCollisions(gCropField);
    RequestMapItemDespawn(field20);
    delete fishing;
    fishing = NULL;
    delete field4C;
    field4C = NULL;
    delete actor80;
    actor80 = NULL;
    delete actor79;
    actor79 = NULL;
    delete actor78;
    actor78 = NULL;
    delete actor77;
    actor77 = NULL;
    delete timer;
    timer = NULL;
#ifdef AWL_HOST
    AwlDestroyWorldItems(field20);
#else
    delete field20;
#endif
    field20 = NULL;
    delete field24;
    field24 = NULL;
#ifdef AWL_HOST
    AwlDestroyWorldEffects(field1C);
#else
    delete field1C;
#endif
    field1C = NULL;
    delete camera;
    camera = NULL;
    delete controller;
    controller = NULL;
    delete activeActor;
    activeActor = NULL;
    if (HasSavedPet()) {
#ifdef AWL_HOST
        delete AwlActivePet();
        AwlActivePet() = NULL;
#else
        delete gRuntimeState->field400;
        gRuntimeState->field400 = NULL;
#endif
    }
    if (HasSavedDog()) {
        delete gRuntimeState->field3FC;
        gRuntimeState->field3FC = NULL;
        ReleaseSavedDogResources();
    }
    DestroyEnvironmentTasks(gDayTimer);
    ReleaseEraseManager(gEraseManager);
    ReleaseShadowResources(gShadowManager);
    SetOcclusionActive(gOcclusionManager, false);
    gMapWorld->Release();
    ReleaseWildlifeResources();
    ReleaseWorldMapCharacterVariants();
    ReleaseWorldMapResources();
}
