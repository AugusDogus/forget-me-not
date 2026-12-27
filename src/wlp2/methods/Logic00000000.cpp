#include "game/CameraPreset.h"
#include "game/FrameEvents.h"
#include "game/ScreenEffect.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#include "game/Scene.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldActor.h"
#include "game/FieldView.h"
#include "game/MotionActor.h"
#include "game/PetController.h"
#include "game/RoomObjects.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "sdk/boot.h"
#include "sdk/modules.h"
#include "sdk/pets.h"
#include "sdk/world.h"
typedef Scene RoomState;
typedef EventManager RoomTransition;
typedef MapItemObjectManager RoomSession;
#else
struct RoomState {
    s32 field00;
    s32 state;
    void (RoomState::*action)();

    explicit RoomState(s32 id);
    void WaitForFade();

    virtual ~RoomState() {}
    virtual s32 Leave() {
        return 0;
    }
    virtual void BeginFrame(u32) {}
    virtual void EndFrame(u32) {}
};

struct RoomObject : Task {
    RoomObject();
    s32 BeginUpdate(u32 events);
    u8 data[0xB8];
};

struct RoomMap : Polymorphic<0x28> {
    RoomMap();
};

struct RoomActorBase : Polymorphic<0x10> {
    u8 data[0x5C];
};

struct RoomPlayer : RoomActorBase, Task {
    explicit RoomPlayer(s32 mode);
    s32 BeginUpdate(u32 events);
    u8 data[0x1510];
};

struct RoomView {
    u8 fields[0x34];
    f32 farPlane;
    f32 nearPlane;
    u8 fields3C[0x5C];
    u8 flag;
    u8 fields99[0x1B];
};

struct RoomCamera : RoomView, Task {
    RoomCamera();
    s32 BeginUpdate(u32 events);
    u8 data[0x88];
};

struct RoomSession {
    RoomSession();
    ~RoomSession();
    u8 fields[0xC8];
};

struct RoomInventory {
    RoomInventory();
    ~RoomInventory();
    u8 fields[0x18];
};

struct RoomActorTask : RoomActorBase, Task {
    explicit RoomActorTask(s32 mode);
    s32 BeginUpdate(u32 events);
    u8 data[0x1C];
};

struct RoomGuest : RoomActorBase, Task {
    RoomGuest(s32 mode, s32 first, s32 second, s32 group, s32 slot);
    s32 BeginUpdate(u32 events);
    u8 data[0x160];
};

struct RoomVisitor : RoomActorBase, Task {
    RoomVisitor(s32 mode, s32 first, s32 second);
    s32 BeginUpdate(u32 events);
    u8 data[0x168];
};

struct RoomExtra : RoomActorBase, Task {
    RoomExtra(s32 mode, s32 first, s32 second);
    s32 BeginUpdate(u32 events);
    u8 data[0xD4];
};

struct RoomEffectBase : Polymorphic<0x10> {
    u8 data[0x70];
};

struct RoomEffect : RoomEffectBase, Task {
    RoomEffect(s32 mode, Vec position, void* data, f32 a, f32 b);
    s32 BeginUpdate(u32 events);
    u8 data[0x1C];
};

struct RoomGuestRecord {
    u8 fields[8];
    s32 room;
    u8 tail[0x88];
};

struct RoomGuestState {
    u8 fields[0x3FC];
    RoomVisitor* visitor;
    RoomGuest* guest;
    u8 fields404[0x10];
    RoomGuestRecord guests[2];
    u8 active;
};
#endif

struct SceneRoom : RoomState {
    explicit SceneRoom(u32 flags);
    ~SceneRoom();
    s32 Leave();
    void EndFrame(u32 events);

    RoomObject* objects;
#ifdef AWL_HOST
    RoomPieces* map;
    Task* player;
    FieldView* camera;
    MapItemObjectManager* session;
    EffectManager* inventory;
    Task* actor;
    PetController* guests[2];
    Task* extras[3];
    FieldActor80* effect;
#else
    RoomMap* map;
    RoomPlayer* player;
    RoomCamera* camera;
    RoomSession* session;
    RoomInventory* inventory;
    RoomActorTask* actor;
    RoomGuest* guests[2];
    RoomExtra* extras[3];
    RoomEffect* effect;
#endif
};

#ifdef AWL_HOST
Scene* AwlCreateRoomScene(u32 flags) {
    return new ("RelocationRoom.cpp", 86) SceneRoom(flags);
}
#endif

extern "C" {
#ifndef AWL_HOST
extern RoomGuestState* gRuntimeState;
#endif
extern void* gResidentManager;
extern void* gShadowManager;
void FinishResidentActionsForSceneExit(RoomActors*);
void RequestMapItemDespawn(RoomSession*);
bool HasSavedPet();
bool HasSavedDog();
void ReleaseSavedDogResources();
void ReleaseRoomObjectResources(RoomObject*);
void ReleaseScenePetTextures(s32, s32);
void ReleaseRoomCharacterModel(s32);
void FreeExtraCatModels(void*);
void ReleaseRoomMapArchives();
void ReleaseShadowResources(void*);
}

SceneRoom::~SceneRoom() {
    FinishResidentActionsForSceneExit(roomActors);
    RequestMapItemDespawn(session);
    delete effect;
    effect = NULL;
    delete actor;
    actor = NULL;
#ifdef AWL_HOST
    AwlDestroyWorldEffects(inventory);
    inventory = NULL;
    AwlDestroyWorldItems(session);
#else
    delete inventory;
    inventory = NULL;
    delete session;
#endif
    session = NULL;
    delete player;
    player = NULL;
#ifdef AWL_HOST
    delete camera;
    camera = NULL;
    if (HasSavedPet()) {
        delete AwlActivePet();
        AwlActivePet() = NULL;
    }
    if (HasSavedDog()) {
        delete gRuntimeState->field3FC;
        gRuntimeState->field3FC = NULL;
        ReleaseSavedDogResources();
    }
    // The room task releases its archive and actors in its destructor.
    delete objects;
    objects = NULL;
    delete map;
#else
    if (camera) {
        reinterpret_cast<Method1<0x100, 0x58, void, s16>*>(camera)->Invoke(1);
    }
    camera = NULL;
    if (HasSavedPet()) {
        delete gRuntimeState->guest;
        gRuntimeState->guest = NULL;
    }
    if (HasSavedDog()) {
        delete gRuntimeState->visitor;
        gRuntimeState->visitor = NULL;
        ReleaseSavedDogResources();
    }
    ReleaseRoomObjectResources(objects);
    delete objects;
    objects = NULL;
    delete map;
#endif
    map = NULL;
    for (u32 i = 0; i < 2; ++i) {
        if (guests[i]) {
            delete guests[i];
            guests[i] = NULL;
#ifdef AWL_HOST
            gRuntimeState->field53C = false;
#else
            gRuntimeState->active = 0;
#endif
        }
    }
    for (s32 i = 0; i < 3; ++i) {
        if (extras[i]) {
            delete extras[i];
            extras[i] = NULL;
        }
    }
    ReleaseScenePetTextures(0, 41);
    ReleaseScenePetTextures(0, 42);
    ReleaseRoomCharacterModel(33);
    ReleaseRoomCharacterModel(32);
    ReleaseRoomCharacterModel(34);
    FreeExtraCatModels(gResidentManager);
    ReleaseRoomMapArchives();
    ReleaseShadowResources(gShadowManager);
}

#ifndef AWL_HOST
struct RoomTransition {
    u8 fields[0x58C];
    s32 mode;
    u8 fields590[0xF0];
    s32 current;

    bool Idle() const {
        return current == -1 && mode == 0;
    }
};
#endif

struct RoomShot {
    f32 height;
    f32 distance;
    f32 angle;
    f32 fov;
    Vec first;
    Vec second;
};

extern "C" {
extern SceneController* gSceneController;
#ifndef AWL_HOST
extern RoomTransition* gEventManager;
extern u8* gSaveGame;
#endif
extern void* gOcclusionManager;
extern void* gMapSoundListener;
extern void* gOrderManager;
extern void* gSoundManager;

CameraPreset roomCameraPreset = {
    {0.0f, 0.0f, 0.0f}, {0.0f, 1.5f, 0.0f}, {-0.14835298f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
    12.0f, 4.0f / 3.0f, 20.0f, 1.0f, 1024.0f,
};

// The first three room IDs have no interior.
RoomShot roomShots[] = {
    {},
    {},
    {},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.7980562f, 3.3095956f, 0.3668852f}, {1.7767086f, 3.3095956f, 4.0309477f}},
    {0.317382f, 8.958984f, 20.885954f, 35.946533f,
     {-1.7119867f, 3.511302f, 2.8668852f}, {1.695703f, 3.511302f, 4.355455f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.7980562f, 3.3095956f, 0.3668852f}, {1.7767086f, 3.3095956f, 4.0309477f}},
    {0.317382f, 8.958984f, 20.885954f, 35.946533f,
     {-1.7119867f, 3.511302f, 2.8668852f}, {1.695703f, 3.511302f, 4.355455f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-5.409024f, 3.1220827f, -13.400076f}, {5.6621003f, 3.1220827f, 3.8300338f}},
    {0.491211f, 8.955322f, 20.885954f, 35.946533f,
     {-4.7552423f, 3.3095956f, 2.257022f}, {4.735577f, 3.3095956f, 4.104206f}},
    {0.781494f, 8.955322f, 20.885954f, 35.946533f,
     {-1.4275773f, 3.9741468f, -1.6356897f}, {1.3889623f, 3.9741468f, 4.874399f}},
    {0.465332f, 8.955322f, 20.885954f, 35.946533f,
     {-1.1195253f, 3.6579847f, 2.3788514f}, {1.1119534f, 3.6579847f, 4.5348735f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.3304971f, 3.3095956f, 1.3688517f}, {1.3199462f, 3.3095956f, 4.119186f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.3291952f, 3.3095956f, 1.3668852f}, {0.3352843f, 3.3095956f, 4.0838895f}},
    {0.883057f, 8.955322f, 7.081087f, 35.946533f,
     {-2.000021f, 1.9870145f, 1.3870173f}, {2.0074f, 1.9870145f, 4.2419066f}},
    {-0.155274f, 8.955322f, 20.885954f, 35.946533f,
     {0.06327621f, 3.0373788f, 2.1511765f}, {0.06327621f, 3.0373788f, 3.3679662f}},
    {0.598145f, 8.955322f, 9.731167f, 35.946533f,
     {-0.00540502f, 2.1118228f, 0.3668852f}, {-0.00540502f, 2.1118228f, 3.6943831f}},
    {0.587162f, 8.955322f, 18.404293f, 35.946533f,
     {-2.1651247f, 3.4390674f, 4.63072f}, {1.9854991f, 3.4390674f, 4.63072f}},
    {0.365967f, 8.750488f, 16.913813f, 35.946533f,
     {-0.41825104f, 2.9117715f, 1.871973f}, {0.19763689f, 2.9117715f, 3.5117288f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.7439848f, 3.3095956f, 0.8668852f}, {0.22f, 3.3095956f, 4.094703f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.3161422f, 3.3095956f, 0.9977083f}, {-1.3161422f, 3.3095956f, 3.0922713f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.6011183f, 3.3095956f, 2.3668852f}, {2.2875247f, 3.3095956f, 4.071583f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.5865465f, 3.3095956f, 4.1209493f}, {0.5929334f, 3.3095956f, 4.096386f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.7337787f, 3.3095956f, -1.6331148f}, {0.79184103f, 3.3095956f, 4.1192517f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.26224157f, 3.3095958f, -1.6331148f}, {0.33474386f, 3.3095958f, 4.087299f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.26224157f, 3.3095958f, -1.6331148f}, {0.33474386f, 3.3095958f, 4.087299f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {0.1440056f, 3.3095956f, -1.6356897f}, {0.1440056f, 3.3095956f, 4.0386705f}},
    {-1.053223f, 10.472168f, 20.885954f, 35.946533f,
     {0.02881386f, 2.6802444f, 3.1464472f}, {0.02881386f, 2.6802444f, 3.1464472f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.6646591f, 3.3095956f, 3.3668852f}, {1.6927595f, 3.3095956f, 4.0868416f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-0.7364565f, 3.3095956f, 4.082181f}, {0.83029836f, 3.3095956f, 4.082181f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.5928495f, 3.3095956f, 4.1014037f}, {1.7621621f, 3.3095956f, 4.1014037f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.6306841f, 3.3095956f, 2.3668852f}, {1.8228804f, 3.3095956f, 4.0993257f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-4.835232f, 3.3095956f, -1.6330881f}, {4.856309f, 3.3095956f, 4.0434337f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-4.8235297f, 3.3095956f, -1.6331139f}, {4.818148f, 3.3095956f, 4.087976f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-2.6953268f, 3.3095956f, 0.8668852f}, {2.7890716f, 3.3095956f, 4.050304f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.574342f, 3.3095956f, 1.3668852f}, {1.6955919f, 3.3095956f, 4.046871f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.5979354f, 3.3095956f, 1.8668852f}, {1.6015097f, 3.3095956f, 4.0014467f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.6704686f, 3.3095956f, 1.3668852f}, {1.3797607f, 3.3095956f, 4.0818086f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-2.8162813f, 3.3095956f, 2.8668852f}, {2.8438993f, 3.3095956f, 4.056335f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-2.8162813f, 3.3095956f, 2.8668852f}, {2.8438993f, 3.3095956f, 4.056335f}},
    {0.116943f, 9.826904f, 14.048568f, 35.946533f,
     {-0.06342689f, 2.502368f, 4.6545696f}, {-0.06342689f, 2.502368f, 4.6945696f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-4.4453473f, 3.3095956f, -0.8295193f}, {0.3533193f, 3.3095956f, 1.045083f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {0.0f, 3.3095956f, 3.3668852f}, {0.0f, 3.3095956f, 4.09706f}},
    {-0.052735f, 8.955322f, 20.885954f, 35.946533f,
     {-0.79273605f, 3.1399179f, 3.3668852f}, {0.8147837f, 3.1399179f, 3.8676324f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-1.1616399f, 3.3095956f, 1.3667259f}, {1.0752125f, 3.3095956f, 4.016594f}},
    {0.604248f, 8.955322f, 9.61124f, 35.946533f,
     {-0.0403778f, 2.099447f, 1.8576756f}, {-0.0403778f, 2.099447f, 3.8934178f}},
};

// The excavation site expands in later chapters.
RoomShot excavationShots[] = {
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-5.4654064f, 0.2545035f, -4.929519f}, {0.2545035f, 3.3095956f, 3.345083f}},
    {0.116943f, 8.955322f, 20.885954f, 35.946533f,
     {-5.4654064f, 3.941637f, -4.929519f}, {2.3533194f, 3.3095956f, 3.345083f}},
};

extern Vec lbl_3_data_C;
void LoadRoomMapArchives();
void QueueBarnAnimalPalettes();
void UpdateBarnAnimalModelForms();
void LoadPendingLivestockPalettes();
void InitializeTemporaryPets();
bool IsTemporaryPetRoom();
void LoadScenePetTextures(s32, s32);
void LoadRoomCharacterModel(s32);
#ifdef AWL_HOST
void SetOrbitCameraBounds(OrbitView*, const Vec*, const Vec*);
void SetOrbitCameraBoundsEnabled(OrbitView*, u8);
void RefreshFieldCameraPlane(FieldView*);
void GetPetActorAndModelIds(s32*, s32*, bool, s32);
#else
void LoadRoomObjectResources(RoomObject*, s32);
void ApplyOrbitCameraSettings(RoomCamera*, const CameraPreset*);
void SetOrbitCameraBounds(RoomCamera*, const Vec*, const Vec*);
void SetOrbitCameraBoundsEnabled(RoomCamera*, s32);
void RefreshFieldCameraPlane(RoomCamera*);
void GetPetActorAndModelIds(s32*, s32*, s32, s32);
#endif
void GetSavedDogIds(s32*, s32*);
void LoadSavedDogResources();
void AllocateExtraCatModels(void*);
void SpawnRoomMapItems(RoomSession*);
void SpawnRoomMapDrops(RoomSession*);
void InitializeShadowManager(void*, s32);
void SetShadowCameraFrustum(void*, f32, f32, f32, f32);
void EnableShadowFog(void*, f32, f32);
void BuildOcclusionFrustum(void*, f32, f32);
void SetMapSoundRoom(void*, s32);
void CheckScheduledFarmOrderEvents(void*);
#ifdef AWL_HOST
bool TryStartMatchingEvent(RoomTransition*, s32, s32, s32);
#else
void TryStartMatchingEvent(RoomTransition*, s32, s32, s32);
#endif
void SetMusicAndEffectsVolume(void*, s32, s32);
}

SceneRoom::SceneRoom(u32 flags) : RoomState(6) {
    s32 room;
    TaskManager* tasks;
    RoomTransition* transition;
#ifndef AWL_HOST
    RoomGuestRecord* record;
#endif
    s32 slot;
    s32 location;
    u8 guestIndex;

    tasks = gTasks;
    transition = gEventManager;
    room = gSceneController->currentMode;
    LoadRoomMapArchives();
    if (flags & 0x100) {
        QueueBarnAnimalPalettes();
        UpdateBarnAnimalModelForms();
        LoadPendingLivestockPalettes();
    }
    if (gSceneController->lastMode == 1 && room == 31) {
        InitializeTemporaryPets();
    }
    if (IsTemporaryPetRoom()) {
        LoadScenePetTextures(0, 41);
        LoadScenePetTextures(0, 42);
#ifdef AWL_HOST
        gRuntimeState->field53C = true;
    } else if (!transition->script.Idle()) {
#else
        gRuntimeState->active = 1;
    } else if (!gEventManager->Idle()) {
#endif
        InitializeTemporaryPets();
    }
    if (room == 41) {
        LoadRoomCharacterModel(33);
        LoadRoomCharacterModel(32);
        LoadRoomCharacterModel(34);
    }
#ifdef AWL_HOST
    map = new ("SceneRoom.cpp", 204) RoomPieces;
    objects = new ("SceneRoom.cpp", 205) RoomObject;
    objects->Load(room);
    camera = new ("SceneRoom.cpp", 208) FieldView;
#else
    map = new ("SceneRoom.cpp", 204) RoomMap;
    objects = new ("SceneRoom.cpp", 205) RoomObject;
    LoadRoomObjectResources(objects, room);
    camera = new ("SceneRoom.cpp", 208) RoomCamera;
#endif

    RoomShot* shot;
    if (room == 40 && gClock->Chapter() >= 1) {
        if (gClock->Chapter() == 1) {
            shot = &excavationShots[0];
        } else {
            shot = &excavationShots[1];
        }
    } else {
        shot = &roomShots[room];
    }
    roomCameraPreset.target.y = shot->height;
    roomCameraPreset.distance = shot->distance;
    roomCameraPreset.rotation.x = 0.017453292f * -shot->angle;
    roomCameraPreset.fieldOfView = shot->fov;
    ApplyOrbitCameraSettings(camera, &roomCameraPreset);
#ifdef AWL_HOST
    camera->enabled = false;
#else
    camera->flag = 0;
#endif
    SetOrbitCameraBounds(camera, &shot->first, &shot->second);
    SetOrbitCameraBoundsEnabled(camera, 1);
    RefreshFieldCameraPlane(camera);

    if (HasSavedPet()) {
        s32 first, second;
        GetPetActorAndModelIds(&first, &second, 1, 0);
#ifdef AWL_HOST
        PetController* guest = new ("SceneRoom.cpp", 251) PetController(first, second, true, 0);
        tasks->Register(guest, 0xB000);
        AwlActivePet() = guest;
#else
        RoomGuest* guest = new ("SceneRoom.cpp", 251) RoomGuest(1, first, second, 1, 0);
        tasks->Register(guest, 0xB000);
        gRuntimeState->guest = guest;
#endif
    }
    if (HasSavedDog()) {
        s32 first, second;
        GetSavedDogIds(&first, &second);
        LoadSavedDogResources();
#ifdef AWL_HOST
        MotionActor* visitor = new ("SceneRoom.cpp", 262) MotionActor(first, second);
        tasks->Register(visitor, 0xB000);
        gRuntimeState->field3FC = visitor;
    }
    location = gSaveGame->player.carried;
#else
        RoomVisitor* visitor = new ("SceneRoom.cpp", 262) RoomVisitor(1, first, second);
        tasks->Register(visitor, 0xB000);
        gRuntimeState->visitor = visitor;
    }
    location = Field<s32>(gSaveGame, 0x11CC8);
#endif
    AllocateExtraCatModels(gResidentManager);
    for (u32 i = 0; i < 2; ++i) {
        guests[i] = NULL;
    }
#ifdef AWL_HOST
    if (gRuntimeState->field53C) {
        for (guestIndex = 0; guestIndex < 2; ++guestIndex) {
            slot = guestIndex;
            s32 first, second;
            GetPetActorAndModelIds(&first, &second, false, slot);
            if (room == AwlTemporaryPet(guestIndex).status.room || location == second) {
                guests[slot] = new ("SceneRoom.cpp", 288) PetController(first, second, false, guestIndex);
#else
    if (gRuntimeState->active == 1) {
        for (guestIndex = 0; guestIndex < 2; ++guestIndex) {
            slot = guestIndex;
            record = &gRuntimeState->guests[slot];
            s32 first, second;
            GetPetActorAndModelIds(&first, &second, 0, slot);
            if (room == record->room || location == second) {
                guests[slot] = new ("SceneRoom.cpp", 288) RoomGuest(1, first, second, 0, slot);
#endif
                tasks->Register(guests[slot], 0xB000);
            }
        }
    }
#ifdef AWL_HOST
    player = AwlCreateWorldPlayer();
    session = AwlCreateWorldItems();
    inventory = AwlCreateWorldEffects();
    actor = AwlCreateWorldTimer();
    if (room == 41) {
        extras[0] = AwlCreateRoomCharacter(33, 34);
        extras[1] = AwlCreateRoomCharacter(32, 33);
        extras[2] = AwlCreateRoomCharacter(34, 35);
#else
    player = new ("SceneRoom.cpp", 294) RoomPlayer(1);
    session = new ("SceneRoom.cpp", 295) RoomSession;
    inventory = new ("SceneRoom.cpp", 296) RoomInventory;
    actor = new ("SceneRoom.cpp", 297) RoomActorTask(1);
    if (room == 41) {
        extras[0] = new ("SceneRoom.cpp", 303) RoomExtra(1, 33, 34);
        extras[1] = new ("SceneRoom.cpp", 304) RoomExtra(1, 32, 33);
        extras[2] = new ("SceneRoom.cpp", 305) RoomExtra(1, 34, 35);
#endif
    } else {
        for (s32 i = 0; i < 3; ++i) {
            extras[i] = NULL;
        }
    }
    if (room == 7 || room == 50) {
        static const Vec position = {2.193f, 0.0f, -23.28f};
#ifdef AWL_HOST
        effect = new ("SceneRoom.cpp", 315) FieldActor80(position, lbl_3_data_C, 2.086f, 0.309f);
#else
        effect = new ("SceneRoom.cpp", 315) RoomEffect(1, position, &lbl_3_data_C, 2.086f, 0.309f);
#endif
        tasks->Register(effect, 0xD000);
    } else {
        effect = NULL;
    }
    SpawnRoomMapItems(session);
    SpawnRoomMapDrops(session);
    tasks->Register(objects, 0xA000);
    tasks->Register(player, 0x5000);
    tasks->Register(camera, 0x3002);
    tasks->Register(actor, 0xD000);
    if (room == 41) {
        for (u32 i = 0; i < 3; ++i) {
            tasks->Register(extras[i], 0xB000);
        }
    }

#ifdef AWL_HOST
    f32 nearPlane = camera->settings.fieldOfView;
    f32 farPlane = camera->settings.aspect;
#else
    f32 nearPlane = camera->nearPlane;
    f32 farPlane = camera->farPlane;
#endif
    InitializeShadowManager(gShadowManager, 1);
    SetShadowCameraFrustum(gShadowManager, nearPlane, farPlane, 1.0f, 15.0f);
    EnableShadowFog(gShadowManager, 12.5f, 15.0f);
    BuildOcclusionFrustum(gOcclusionManager, nearPlane, farPlane);
    SetMapSoundRoom(gMapSoundListener, room);
    const SceneController* controller = gSceneController;
    switch (controller->lastScene) {
    case 4:
    case 6:
        if (controller->flag) {
            CheckScheduledFarmOrderEvents(gOrderManager);
            TryStartMatchingEvent(transition, 1, controller->lastMode, controller->currentMode);
        }
        break;
    case 5:
        break;
    case 28:
    case 30:
        TryStartMatchingEvent(transition, 6, 0, 0);
        break;
    case 29:
        TryStartMatchingEvent(transition, 6, 1, 0);
        break;
    }
#ifdef AWL_HOST
    if (transition->script.Idle()) {
#else
    if (transition->Idle()) {
#endif
        GXColor from = {0, 0, 0, 255};
        GXColor to = {0, 0, 0, 0};
        gScreenEffects->fade.Start(from, to, 1.0f, false, false);
#ifdef AWL_HOST
        SetMusicAndEffectsVolume(AwlGetSoundStudio(gSoundManager), 127, 200);
        gClock->running = false;
        callback = &RoomState::WaitForFade;
#else
        SetMusicAndEffectsVolume(Field<void*>(gSoundManager, 0x4C), 127, 200);
        gClock->running = false;
        action = &RoomState::WaitForFade;
#endif
    }
}
