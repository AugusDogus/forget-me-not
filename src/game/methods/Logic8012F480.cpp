#include "game/DayTimer.h"
#include "game/Directions.h"
#include "game/FarmPlots.h"
#include "game/Memory.h"
#include "game/TaskCallbacks.inl"

#ifdef AWL_HOST
#include "game/SkyTasks.h"
#include "game/WeatherParticles.h"
#include "sdk/modules.h"
#include "sdk/lighting.h"

extern "C" Task* AwlCreateTerrainManager(const char* file, int line);
extern "C" Task* AwlCreateMapObjects(const char* file, int line);
extern "C" void AwlCloseMapObjects(Task* task);
#endif

struct DayTimerOwner : Singleton<DayTimer, &gDayTimer> {
    virtual ~DayTimerOwner();
};

DayTimerOwner::~DayTimerOwner() {}

struct Item_8001A4D4;

namespace EnvTasks {
#ifdef AWL_HOST
typedef Task Sky;
typedef SunTask Sun;
typedef MoonTask Moon;
typedef CloudTask Clouds;
typedef ObjectDrop Drops;
#else
struct Sky : Task {
    Sky();
    virtual ~Sky();
    s32 BeginUpdate(u32);
    u8 data[0xBC - 0x4C];
};

struct Sun : Task {
    Sun();
    virtual ~Sun();
    s32 BeginUpdate(u32);
    u8 data[0x78 - 0x4C];
};

struct Moon : Task {
    Moon();
    virtual ~Moon();
    s32 BeginUpdate(u32);
    u8 data[0x7C - 0x4C];
};

struct Clouds : Task {
    Clouds();
    virtual ~Clouds();
    s32 BeginUpdate(u32);
    u8 data[0xCC - 0x4C];
};

struct Drops : Task {
    Drops();
    virtual ~Drops();
    s32 BeginUpdate(u32);
    u8 data[0x80 - 0x4C];
};

#endif

struct Leaves : Task {
    Leaves();
    virtual ~Leaves();
    s32 BeginUpdate(u32);
#ifdef AWL_HOST
    void* effect;
#else
    u8 data[4];
#endif
};

struct Stars : Task {
    Stars();
    virtual ~Stars();
    s32 BeginUpdate(u32);
};

struct Effect100 : Task {
    Effect100();
    virtual ~Effect100();
    s32 BeginUpdate(u32);
};

#ifdef AWL_HOST
typedef Task Ground;
typedef Task Lights;
typedef Task MapObject;
#else
struct MapListener : ListNode<MapListener> {
    MapListener();
    virtual ~MapListener();
    virtual void Load();
    virtual void Release();
};

struct Ground : Task, MapListener {
    Ground();
    virtual ~Ground();
    s32 BeginUpdate(u32);
    u8 data[0x14];
};

struct LightData {
    u8 data[0x484];
    virtual ~LightData();
};

struct Lights : LightData, Task {
    Lights();
    virtual ~Lights();
    s32 BeginUpdate(u32);
    void Load(const char* lights, const char* ambient, const char* fog);
    void Release();
};

struct MapPass : DrawTask {
    virtual ~MapPass();
    s32 Draw(u32);
    void* owner;
};

struct ObjectPass : DrawTask {
    virtual ~ObjectPass();
    s32 Draw(u32);
    void* owner;
};

struct ObjectList : IntrusiveList<Item_8001A4D4> {
    virtual ~ObjectList() {}
};

struct MapObject : Task, MapListener {
    MapObject();
    virtual ~MapObject();
    s32 BeginUpdate(u32);
    virtual void Load();
    virtual void Release();
    void Open(s32);
    void Close();

    void *field60, *field64, *field68, *field6C, *field70;
    MapPass map;
    ObjectPass secondary;
    ObjectList objects;
    ObjectList lights;
    s32 scene;
};

#endif

extern "C" {
Vec directions_802C1210[4] = {axisNorth, axisSouth, axisWest, axisEast};
char mapLightFile[12] = "mapenv.llt";
char mapAmbientFile[12] = "mapenv.lam";
char mapFogFile[12] = "mapenv.lfg";

Sky* environmentSkyTask;
Sun* environmentSunTask;
Moon* environmentMoonTask;
Clouds* environmentCloudTask;
Drops* environmentDropTask;
Leaves* environmentLeafTask;
Stars* environmentStarTask;
Effect100* environmentWindTask;
Ground* environmentTerrainTask;
Lights* environmentLightsTask;
MapObject* environmentMapObjectTask;
FarmPlots* environmentFarmPlotsTask;
}

extern "C" void CreateEnvironmentTasks(void*, u32 flags) {
    TaskManager* tasks = TaskManager::Instance();
    if (flags & 1) {
#ifdef AWL_HOST
        environmentSkyTask = AwlCreateSkyTask("Env.cpp", 214);
#else
        environmentSkyTask = new ("Env.cpp", 214) Sky;
#endif
        tasks->Register(environmentSkyTask, 0xD002);
    }
    if (flags & 2) {
        environmentSunTask = new ("Env.cpp", 219) Sun;
        tasks->Register(environmentSunTask, 0xD001);
    }
    if (flags & 4) {
        environmentMoonTask = new ("Env.cpp", 224) Moon;
        tasks->Register(environmentMoonTask, 0xD001);
    }
    if (flags & 8) {
        environmentCloudTask = new ("Env.cpp", 229) Clouds;
        tasks->Register(environmentCloudTask, 0xD001);
    }
    if (flags & 0x30) {
        environmentDropTask = new ("Env.cpp", 234) Drops;
        tasks->Register(environmentDropTask, 0xD001);
    }
    if (flags & 0x40) {
        environmentLeafTask = new ("Env.cpp", 239) Leaves;
        tasks->Register(environmentLeafTask, 0xD001);
    }
    if (flags & 0x80) {
        environmentStarTask = new ("Env.cpp", 244) Stars;
        tasks->Register(environmentStarTask, 0xD001);
    }
    if (flags & 0x100) {
        environmentWindTask = new ("Env.cpp", 249) Effect100;
        tasks->Register(environmentWindTask, 0x3001);
    }
    if (flags & 0x200) {
#ifdef AWL_HOST
        environmentTerrainTask = AwlCreateTerrainManager("Env.cpp", 256);
#else
        environmentTerrainTask = new ("Env.cpp", 256) Ground;
#endif
        tasks->Register(environmentTerrainTask, 0xA000);
    }
    if (flags & 0x400) {
#ifdef AWL_HOST
        environmentLightsTask = AwlCreateLightingTask("Env.cpp", 261, mapLightFile, mapAmbientFile, mapFogFile);
#else
        environmentLightsTask = new ("Env.cpp", 261) Lights;
        environmentLightsTask->Load(mapLightFile, mapAmbientFile, mapFogFile);
#endif
        tasks->Register(environmentLightsTask, 0x3003);
    }
    if (flags & 0x800) {
#ifdef AWL_HOST
        environmentMapObjectTask = AwlCreateMapObjects("Env.cpp", 267);
#else
        environmentMapObjectTask = new ("Env.cpp", 267) MapObject;
        environmentMapObjectTask->Open(0);
#endif
        tasks->Register(environmentMapObjectTask, 0xA000);
    }
    if (flags & 0x1000) {
        environmentFarmPlotsTask = new ("Env.cpp", 273) FarmPlots;
        tasks->Register(environmentFarmPlotsTask, 0xA000);
    }
}

template <class T> inline void Destroy(T*& task) {
    if (task) {
        delete task;
        task = NULL;
    }
}

extern "C" void DestroyEnvironmentTasks(void*) {
    Destroy(environmentSkyTask);
    Destroy(environmentSunTask);
    Destroy(environmentMoonTask);
    Destroy(environmentCloudTask);
    Destroy(environmentDropTask);
    Destroy(environmentLeafTask);
    Destroy(environmentStarTask);
    Destroy(environmentWindTask);
    Destroy(environmentTerrainTask);
    if (environmentLightsTask) {
#ifdef AWL_HOST
        AwlReleaseLightingTask(environmentLightsTask);
#else
        environmentLightsTask->Release();
#endif
        Destroy(environmentLightsTask);
    }
    if (environmentMapObjectTask) {
#ifdef AWL_HOST
        AwlCloseMapObjects(environmentMapObjectTask);
#else
        environmentMapObjectTask->Close();
#endif
        Destroy(environmentMapObjectTask);
    }
    Destroy(environmentFarmPlotsTask);
}

#ifndef AWL_HOST
MapObject::MapObject()
    : field60(NULL), field64(NULL), field68(NULL), field6C(NULL), field70(NULL), scene(0) {}
#endif
} // namespace EnvTasks
