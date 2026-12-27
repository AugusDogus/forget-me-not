#include "game/FishRecord.h"
#include "game/FishingMotion.h"
#include "game/MapWorld.h"
#include "game/Scene.h"

#ifdef AWL_HOST
#include "game/FishingManager.h"
#else
extern FishingManager* gFishingManager;

struct FishingManager : Task, Singleton<FishingManager, &gFishingManager> {
    FishingManager();
    virtual ~FishingManager();
    virtual s32 BeginUpdate(u32 events);

    FishingView* view;
    FishingTask* fish;
    FishingCatch cast;
    Vec direction;
    FishingCatch::State state;
    s32 timer;
    bool enabled;
};
#endif

extern "C" {
void QueueScenePairEvent();
void QueueSceneChangeEvent();
bool IsSceneInPairGroup(int);
bool CanFishAtMapPoint(MapWorld*, const Vec*);
extern MapWorld* gMapWorldAlias;

s32 GetFishReelFrames(FishingManager*, s32 fishIndex) {
    const f32 framesPerSecond = 60.0f;
    const f32 reelScale = 2.0f;
    const FishRecord* fish = GetFishRecord(fishIndex);
    return static_cast<s32>(framesPerSecond * (reelScale * fish->reelTime));
}

bool TryBeginFishingReel(FishingManager* manager) {
    if (manager->state != FishingCatch::Waiting) {
        return false;
    }
    if (TryHookFish(manager)) {
        manager->state = FishingCatch::Reeling;
        BeginReelingFish(manager);
        return true;
    }
    manager->state = FishingCatch::Idle;
    return false;
}

bool ResolveFishingCast(FishingManager* manager) {
    if (CanFishAtMapPoint(gMapWorldAlias, &manager->cast.position)) {
        BeginFishingWait(manager);
        return true;
    }
    RejectFishingCast(manager);
    return false;
}

void ChangeMotionSequence(MotionSequence* sequence, const MotionStep* first) {
    if (SelectMotionSequence(sequence, first)) {
        StartMotionStep(sequence);
    }
}

void RequestPostEventScene(SceneController* controller) {
    controller->restrictTasks = false;
    controller->flag = false;
    controller->nextScene = 2;
    QueueSceneChangeEvent();
    if (IsSceneInPairGroup(2) && IsSceneInPairGroup(controller->currentScene)) {
        QueueScenePairEvent();
    }
}
}
