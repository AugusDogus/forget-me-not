#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/Scene.h"
#include "game/ResourceArchive.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "game/AnimalActors.h"
#include "game/EventInterpreter.h"
#include "game/OrderManager.h"
#include "game/RecordPlayer.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/ResidentSlots.h"
#include "sdk/boot.h"
#endif

struct SceneArchive;
extern SceneArchive* gPathDataArchive;
extern "C" void ClosePathDataArchive(SceneArchive*);

struct SceneArchive : Singleton<SceneArchive, &gPathDataArchive> {
    ResourceArchive archive;

    SceneArchive();

    ~SceneArchive() {
        ClosePathDataArchive(this);
    }
};

struct SceneView {
    u8 data[sizeof(Task) + sizeof(void*)]; // Task and SoundStudio*
    void* layers;
};

#ifndef AWL_HOST
struct SceneArea {
    u8 data[0x80];
    SceneArea();
    ~SceneArea();
};
#endif

struct SceneRoomActors : RoomActors {
    u8 extra[0x2B4 - sizeof(RoomActors)];
    SceneRoomActors();
    ~SceneRoomActors();
};

struct SceneSettings {
    u8 data[0xC];
    SceneSettings(void*);
    ~SceneSettings();
};

struct SceneLayer {
    u8 data[0x28];
    virtual ~SceneLayer();
};

struct OverlayTask : SceneLayer, Task {
    u8 fields[0xC0 - 0x2C - 0x4C];
    OverlayTask();
    s32 BeginUpdate(u32);
    void Setup();
};

template <u32 Size> struct SceneTask : Task {
    u8 fields[Size - 0x4C];
    SceneTask();
    s32 BeginUpdate(u32);
};

struct SceneActorBase {
    virtual ~SceneActorBase();
    s32 id;
    s32 type;
    s32 room;
};

struct SceneActor : virtual SceneActorBase {
    u8 fields[0x98];
    SceneActor();
};

extern "C" {
#ifdef AWL_HOST
void AwlCreateRoomActors(const char*, int);
void AwlDestroyRoomActors();
#else
extern u8* gRuntimeState;
extern Task* gSaveGame;
extern Task* gOrderManager;
extern SceneArea* gAnimalActors;
#endif
extern SceneLayer* gWildPlantManager;
#ifdef AWL_HOST
extern TaskLinks* gCropField;
extern TaskLinks* gFieldManager;
#else
extern Task* gCropField;
extern Task* gFieldManager;
#endif
extern void* gMapSoundListener;
#ifndef AWL_HOST
extern SceneSettings* gRecordPlayer;
#endif
#ifndef AWL_HOST
extern Task* gResidentManager;
#endif
extern Task* gIconManager;
#ifndef AWL_HOST
extern Task* gEventManager;
#endif
extern SceneView* gSoundManager;
extern SceneController* gSceneController;

void BeforeSceneInitialization();
void UpdateSoundListenerPose(SceneView*, Vec*, Vec*);
void RegisterSceneSoundListener(SceneView*, f32, f32);
void PushSoundArchiveGroup(void*, s32, s32);
void AssignSoundEffectVolumeGroups();
void InitializeMapSoundListener(void*);
void LoadPathDataArchive(SceneArchive*);
void ShutdownMapSoundListener(void*);
void PopSoundArchiveGroup(void*);
void ResetSceneSoundListener(SceneView*);
void AfterSceneShutdown();

s32 UpdateInitializationScene() {
#ifdef AWL_HOST
    RuntimeState* state = gRuntimeState;
    BeforeSceneInitialization();
    if (state->field568 != 2) {
#else
    u8* state = gRuntimeState;
    BeforeSceneInitialization();
    if (Field<s32>(state, 0x568) != 2) {
#endif
        gClock->Set(0, 0, 0, 0, 0, 0, 0);
    }
    gTasks->Register(gSaveGame, 0x4000);
#ifdef AWL_HOST
    new ("SceneInit.cpp", 104) EventManager;
#else
    new ("SceneInit.cpp", 104) SceneTask<0x4580>;
#endif
    new ("SceneInit.cpp", 106) SceneArchive;
#ifdef AWL_HOST
    AwlCreateIconManager("SceneInit.cpp", 107);
    gTasks->Register(new ("SceneInit.cpp", 108) ResidentSlots, 0xF000);
#else
    new ("SceneInit.cpp", 107) SceneActor;
    gTasks->Register(new ("SceneInit.cpp", 108) SceneTask<0x6BF4>, 0xF000);
#endif

    SceneView* const view = gSoundManager;
#ifdef AWL_HOST
    UpdateSoundListenerPose(view, &state->position, &state->direction);
#else
    UpdateSoundListenerPose(view, &Field<Vec>(state, 0x54C), &Field<Vec>(state, 0x558));
#endif
    RegisterSceneSoundListener(view, 20.0f, 20.0f);
    PushSoundArchiveGroup(view->layers, 43, 0);
    PushSoundArchiveGroup(view->layers, 31, 0);
    PushSoundArchiveGroup(view->layers, 32, 0);
    PushSoundArchiveGroup(view->layers, 33, 0);
    PushSoundArchiveGroup(view->layers, 34, 0);
    PushSoundArchiveGroup(view->layers, 30, 0);
    AssignSoundEffectVolumeGroups();

#ifdef AWL_HOST
    ConstructRecordPlayer(new ("SceneInit.cpp", 122) RecordPlayer, &gSaveGame->recordPlayer);
#else
    new ("SceneInit.cpp", 122) SceneSettings(&Field<u8>(gSaveGame, 0x27E34));
#endif
    InitializeMapSoundListener(gMapSoundListener);
    LoadPathDataArchive(gPathDataArchive);
#ifdef AWL_HOST
    AwlCreateRoomActors("SceneInit.cpp", 169);
#else
    new ("SceneInit.cpp", 169) SceneRoomActors;
#endif
#ifdef AWL_HOST
    AwlCreateFieldManager("SceneInit.cpp", 170);
    AwlCreateCropField("SceneInit.cpp", 171);
    new ("SceneInit.cpp", 173) AnimalActors;
#else
    new ("SceneInit.cpp", 170) SceneTask<0x51C>;
    new ("SceneInit.cpp", 171) SceneTask<0xA70>;
    new ("SceneInit.cpp", 173) SceneArea;
#endif

#ifdef AWL_HOST
    gTasks->Register(AwlCreateWildPlantManager("SceneInit.cpp", 175), 0xD000);
#else
    OverlayTask* overlay = new ("SceneInit.cpp", 175) OverlayTask;
    overlay->Setup();
    gTasks->Register(overlay, 0xD000);
#endif
#ifdef AWL_HOST
    gTasks->Register(new ("SceneInit.cpp", 179) OrderManager, 0x1010);
#else
    gTasks->Register(new ("SceneInit.cpp", 179) SceneTask<0x388>, 0x1010);
#endif
    gSceneController->Request(2, false);
    return 0;
}

s32 UpdateShutdownScene() {
    delete gOrderManager;
#ifdef AWL_HOST
    AwlDestroyWildPlantManager();
#else
    delete gWildPlantManager;
#endif
    delete gAnimalActors;
    delete gCropField;
    delete gFieldManager;
#ifdef AWL_HOST
    AwlDestroyRoomActors();
#else
    delete static_cast<SceneRoomActors*>(roomActors);
#endif
    ShutdownMapSoundListener(gMapSoundListener);
#ifdef AWL_HOST
    DestroyRecordPlayer(gRecordPlayer, 1);
#else
    delete gRecordPlayer;
#endif
    delete gResidentManager;
#ifdef AWL_HOST
    AwlDestroyIconManager();
#else
    delete gIconManager;
#endif
    delete gPathDataArchive;
    delete gEventManager;

    SceneView* const view = gSoundManager;
    PopSoundArchiveGroup(view->layers);
    PopSoundArchiveGroup(view->layers);
    PopSoundArchiveGroup(view->layers);
    PopSoundArchiveGroup(view->layers);
    PopSoundArchiveGroup(view->layers);
    PopSoundArchiveGroup(view->layers);
    ResetSceneSoundListener(view);
    static_cast<ScheduledTask*>(gSaveGame)->Unlink();
    AfterSceneShutdown();
    gSceneController->Request(42, false);
    return 0;
}
}
