#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/Scene.h"
#include "game/ResourceArchive.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"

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
    u8 data[0x50];
    void* layers;
};

struct SceneArea {
    u8 data[0x80];
    SceneArea();
    ~SceneArea();
};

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
    u8 fields[0xC0 - sizeof(SceneLayer) - sizeof(Task)];
    OverlayTask();
    s32 BeginUpdate(u32);
    void Setup();
};

template <u32 Size> struct SceneTask : Task {
    u8 fields[Size - sizeof(Task)];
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
extern u8* gRuntimeState;
extern Task* gSaveGame;
extern Task* gOrderManager;
extern SceneLayer* gWildPlantManager;
extern SceneArea* gAnimalActors;
extern Task* gCropField;
extern Task* gFieldManager;
extern void* gMapSoundListener;
extern SceneSettings* gRecordPlayer;
extern Task* gResidentManager;
extern Task* gIconManager;
extern Task* gEventManager;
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
    u8* state = gRuntimeState;
    BeforeSceneInitialization();
    if (Field<s32>(state, 0x568) != 2) {
        gClock->Set(0, 0, 0, 0, 0, 0, 0);
    }
    gTasks->Register(gSaveGame, 0x4000);
    new ("SceneInit.cpp", 104) SceneTask<0x4580>;
    new ("SceneInit.cpp", 106) SceneArchive;
    new ("SceneInit.cpp", 107) SceneActor;
    gTasks->Register(new ("SceneInit.cpp", 108) SceneTask<0x6BF4>, 0xF000);

    SceneView* const view = gSoundManager;
    UpdateSoundListenerPose(view, &Field<Vec>(state, 0x54C), &Field<Vec>(state, 0x558));
    RegisterSceneSoundListener(view, 20.0f, 20.0f);
    PushSoundArchiveGroup(view->layers, 43, 0);
    PushSoundArchiveGroup(view->layers, 31, 0);
    PushSoundArchiveGroup(view->layers, 32, 0);
    PushSoundArchiveGroup(view->layers, 33, 0);
    PushSoundArchiveGroup(view->layers, 34, 0);
    PushSoundArchiveGroup(view->layers, 30, 0);
    AssignSoundEffectVolumeGroups();

    new ("SceneInit.cpp", 122) SceneSettings(&Field<u8>(gSaveGame, 0x27E34));
    InitializeMapSoundListener(gMapSoundListener);
    LoadPathDataArchive(gPathDataArchive);
    new ("SceneInit.cpp", 169) SceneRoomActors;
    new ("SceneInit.cpp", 170) SceneTask<0x51C>;
    new ("SceneInit.cpp", 171) SceneTask<0xA70>;
    new ("SceneInit.cpp", 173) SceneArea;

    OverlayTask* overlay = new ("SceneInit.cpp", 175) OverlayTask;
    overlay->Setup();
    gTasks->Register(overlay, 0xD000);
    gTasks->Register(new ("SceneInit.cpp", 179) SceneTask<0x388>, 0x1010);
    gSceneController->Request(2, false);
    return 0;
}

s32 UpdateShutdownScene() {
    delete gOrderManager;
    delete gWildPlantManager;
    delete gAnimalActors;
    delete gCropField;
    delete gFieldManager;
    delete static_cast<SceneRoomActors*>(roomActors);
    ShutdownMapSoundListener(gMapSoundListener);
    delete gRecordPlayer;
    delete gResidentManager;
    delete gIconManager;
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
