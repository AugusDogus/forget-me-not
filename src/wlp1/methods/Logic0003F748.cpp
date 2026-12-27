#include "game/ConsoleDream.h"
#include "game/Field.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "game/MapItemObjectManager.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#else
namespace ConsoleDream {
struct Records {
    u8 data[0x1C9C];
    GameTime wake;
};

struct SaveData {
    u8 data[0x10000];
    Records records;
    u8 data11CA4[0x40];
    u32 frames;
    u8 tail[0x2A394 - 0x11CE8];

    Records* GetRecords() {
        return &records;
    }

    u32 EndFrame() const {
        u32 delay = frames;
        return delay + GetFrameCount();
    }
};
} // namespace ConsoleDream

extern ConsoleDream::SaveData* gSaveGame;
extern void* gRuntimeState;
#endif
extern bool wakeTimeReached;
extern bool lbl_2_bss_429;
extern bool lbl_2_bss_42A;
extern GameTime wakeTime;
extern u32 lbl_2_data_4198;

namespace ConsoleDream {
#ifdef AWL_HOST
typedef MapItemObjectManager SleepResources;
#else
struct SleepResources {
    SleepResources();
    ~SleepResources();
    u8 data[0xC8];
};
#endif

extern "C" {
extern SleepResources* lbl_2_bss_440;
#ifdef AWL_HOST
void RequestMapItemDespawn();
void ResetDogMotionForSleep(DogMotionRecord*);
void ResetPetForSleep(PetSave*);
#else
void RequestMapItemDespawn(SleepResources*);
void UnsetGameTime(GameTime*);
void UpdateChildScheduleIfDue(void*, GameTime*);
void ResetDogMotionForSleep(void*);
void ResetPetForSleep(void*);
#endif
void InitializeTemporaryPets();
void OpenDreamCardMenu(Scene*);
void StartDreamMovie(Scene*);
void AdvanceDreamClockFrame();
void OnDreamDayChange();
void RoundDreamClockUpToMinute(Sleep*);
void SetDreamWakeMidnight(Sleep*);
void SetDreamWakeMinute(Sleep*);
void ReleaseCardMenuGraphics();
bool GetCardMenuResult(Task*, ConsoleMovie::Transition*);
}

Scene::Scene(s32 id, s32 initialMode)
#ifdef AWL_HOST
    : SceneBase(id), movie(NULL), cardMenu(NULL), endFrame(GetFrameCount() + gSaveGame->player.dreamFrames),
      flag24(false),
#else
    : SceneBase(id), movie(NULL), cardMenu(NULL), endFrame(gSaveGame->EndFrame()), flag24(false),
#endif
      changingChapter(false) {
    switch (initialMode) {
    case 0:
        OpenDreamCardMenu(this);
        break;
    case 1:
        StartDreamMovie(this);
        break;
    default:
        return;
    }
    mode = initialMode;
}

extern "C" void StartDreamMovie(Scene* scene) {
    if (!scene->movie) {
        scene->movie = new ("SceneConsoleDream.cpp", 103) ConsoleMovie::Dream;
        gTasks->Register(scene->movie, 0xE001);
        SetFrameCallback(AdvanceDreamClockFrame);
        if (lbl_2_bss_429) {
            OnDreamDayChange();
        }
        RoundDreamClockUpToMinute(&scene->sleep);
        if (lbl_2_bss_42A) {
            SetDreamWakeMidnight(&scene->sleep);
            scene->changingChapter = true;
        } else {
            SetDreamWakeMinute(&scene->sleep);
        }
        gMapWorld->LoadAll();
        scene->state = 0xE;
    }
}

extern "C" void AwaitDreamCardMenu(Scene* scene) {
    if (GetCardMenuResult(scene->cardMenu, &scene->cardResult)) {
        if (scene->cardMenu) {
            ReleaseCardMenuGraphics();
            delete scene->cardMenu;
            scene->cardMenu = NULL;
        }
        StartDreamMovie(scene);
    }
}

#ifndef AWL_HOST
inline u8* Save() {
    return reinterpret_cast<u8*>(gSaveGame);
}

inline void* State() {
    return gRuntimeState;
}

#endif

Sleep::Sleep() {
    wakeTimeReached = false;
    UnsetGameTime(&wakeTime);
#ifdef AWL_HOST
    UpdateChildScheduleIfDue(&gSaveGame->schedule, *gClock);
    gRuntimeState->field3F8 = 0x2C + NextRandom() % (lbl_2_data_4198 + 1);
#else
    UpdateChildScheduleIfDue(Save() + 0x29A08, GameClock::Instance());
    Field<u32>(State(), 0x3F8) = 0x2C + NextRandom() % (lbl_2_data_4198 + 1);
#endif
    lbl_2_bss_440 = new ("Sleep.cpp", 40) SleepResources;
#ifdef AWL_HOST
    if (gSaveGame->dogId != -1) {
        ResetDogMotionForSleep(&gSaveGame->dogMotion);
    }
    if (gSaveGame->catId != -1) {
        ResetPetForSleep(&gSaveGame->pet);
    }
#else
    if (Field<s32>(Save(), 0x29A60) != -1) {
        ResetDogMotionForSleep(Save() + 0x14DE4);
    }
    if (Field<s32>(Save(), 0x29A64) != -1) {
        ResetPetForSleep(Save() + 0x14D50);
    }
#endif
    InitializeTemporaryPets();
    GameTime* now = GameClock::Instance();
#ifdef AWL_HOST
    const GameTime* wake = &gSaveGame->player.wakeTime;
#else
    Records* records = gSaveGame->GetRecords();
    GameTime* wake = &records->wake;
#endif
    lbl_2_bss_429 = now->TotalDays() < wake->TotalDays();
    lbl_2_bss_42A = now->Chapter() < wake->Chapter() || wake->PastLastChapter();
}

Sleep::~Sleep() {
#ifdef AWL_HOST
    RequestMapItemDespawn();
#else
    RequestMapItemDespawn(lbl_2_bss_440);
#endif
    delete lbl_2_bss_440;
    lbl_2_bss_440 = NULL;
}
} // namespace ConsoleDream

extern bool wakeTimeReached;
extern bool lbl_2_bss_42A;
extern GameTime wakeTime;
extern const u32 lbl_2_rodata_1798;
extern const u32 lbl_2_rodata_179C;

namespace ConsoleDream {
struct DayChange {
    DayChange();
    void Apply();
};

extern "C" void ApplyDreamDayChangeOnce();
extern "C" void UpdateWeather(Weather*, u32);

inline void Advance(GameClock* clock, TaskManager* tasks) {
    bool running = clock->running;
    clock->running = true;
    for (int i = 0; i < 4; ++i) {
        u32 events = GetFrameEvents();
        events |= lbl_2_rodata_1798;
        events |= lbl_2_rodata_179C;
        if (!wakeTimeReached && (events & 0x10) && !lbl_2_bss_42A) {
            DayChange change;
            change.Apply();
            ApplyDreamDayChangeOnce();
            events &= ~0x10;
        }
        if (wakeTime <= *clock) {
            wakeTimeReached = true;
            break;
        }
        tasks->BeginUpdate(events);
        tasks->Update(events);
        tasks->EndUpdate(events);
        tasks->UpdateQueue::Clear();
        tasks->DrawQueue::Clear();
        clock->AddMinutes(1);
        UpdateWeather(gWeather, events);
    }
    clock->running = running;
}

extern "C" void AdvanceDreamClockFrame() {
    Advance(GameClock::Instance(), TaskManager::Instance());
}
} // namespace ConsoleDream

extern bool lbl_2_bss_448;
extern "C" void UpdateWeather(Weather*, u32);

extern "C" void ApplyDreamDayChangeOnce() {
    if (!lbl_2_bss_448) {
        TaskManager* tasks = TaskManager::Instance();
        UpdateWeather(gWeather, 0x10);
        u32 events = GetFrameEvents();
        events &= 0xC0;
        events |= 0x1010;
        tasks->BeginUpdate(events);
        tasks->Update(events);
        tasks->EndUpdate(events);
        tasks->UpdateQueue::Clear();
        tasks->DrawQueue::Clear();
        lbl_2_bss_448 = true;
    }
}
