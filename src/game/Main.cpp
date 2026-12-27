#include "game/Camera.h"
#include "game/Dvd.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Memory.h"
#include "game/Random.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/ShadowManager.h"
#include "game/Wind.h"
#include "hsd/Controller.h"

char mainSource[] = "Main.cpp";

void InitializeGame();
void DispatchReset(bool enabled);

// Allocation sizes and line numbers are retained by the game's debug allocator.
#ifdef AWL_HOST
#include "game/Preload.h"
#include "sdk/boot.h"
#include "sdk/gx_between.h"
struct Environment { Environment(); void* table; };
#else
struct Task801548A4 : Task {
    Task801548A4();
    s32 BeginUpdate(u32 events);
    u8 data[0xC];
};
struct EraseManager { EraseManager(); u8 data[0x20C]; };
struct Environment { Environment(); u8 data[4]; };
struct OcclusionManager { OcclusionManager(); u8 data[0x50]; };
struct PreloadManager { PreloadManager(); u8 data[0x90]; };
struct Task8017617C : Task {
    Task8017617C();
    s32 BeginUpdate(u32 events);
    u8 data[0x64];
};

extern Task8017617C* gTask8017617C;
#endif

void main() {
    InitializeGame();

    Screen* screen = gScreen;
    TaskManager* tasks = gTasks;
    tasks->Register(new (mainSource, 117) ScreenProjection, 0xE000);
    SceneController* scenes = new (mainSource, 120) SceneController;
#ifdef AWL_HOST
    AwlCreateFileUpdater(mainSource, 121);
    AwlCreateEraseManager(mainSource, 124);
#else
    new (mainSource, 121) Task801548A4;
    new (mainSource, 124) EraseManager;
#endif
    new (mainSource, 125) Environment;
    new (mainSource, 126) ShadowManager;
#ifdef AWL_HOST
    AwlCreateOcclusionManager(mainSource, 127);
#else
    new (mainSource, 127) OcclusionManager;
#endif
    new (mainSource, 128) PreloadManager;
    new (mainSource, 129) Weather;
    new (mainSource, 130) Wind::Manager;
    Wind::Manager::Instance()->SetSpeed(1);
    Wind::Manager::Instance()->SetDirection(0);
#ifdef AWL_HOST
    gTasks->Register(AwlCreateTaskQueues(mainSource, 133), 0x101);
#else
    new (mainSource, 133) Task8017617C;
    gTasks->Register(gTask8017617C, 0x101);
#endif
    scenes->Request(41, false);
    tasks->Register(scenes, 1);

    for (;;) {
        u32 retrace = VIGetRetraceCount();
        DispatchReset(true);
        u32 events = GetFrameEvents();
        gCamera->Reset();
        NextRandom();
        CheckDvdErrors(gDvdErrorScreen, false);

        events &= ~0x10;
#ifdef AWL_HOST
        AwlObserveFrame(events);
#endif
        scenes->Update(events);
        tasks->BeginUpdate(events);
        tasks->Update(events);
        tasks->EndUpdate(events);
        scenes->current->EndFrame(events);
        tasks->UpdateQueue::Update(events);
        tasks->UpdateQueue::Clear();

        screen->ReadDrawSync(0);
#ifdef AWL_HOST
        awl::gx::between::begin(scenes->currentScene, scenes->currentMode, scenes->interval);
#endif
        screen->BeginFrame();
        QueueDrawPasses();
        tasks->DrawQueue::Draw(events);
#ifdef AWL_HOST
        awl::gx::between::end();
#endif
        tasks->DrawQueue::Clear();
        screen->SetDrawSync();
        if (GetFrameCallback()) {
            GetFrameCallback()();
        }
        while (VIGetRetraceCount() - retrace < scenes->interval - 1) {}
        screen->UpdateFrameBuffer();
        AdvanceFrame();
        HSD_PadRenewStatus();
    }
}
