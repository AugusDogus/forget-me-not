#include "disc.h"
#include "game/DayTimer.h"
#include "game/EventInterpreter.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/LoadQueue.h"
#include "game/MapWorld.h"
#include "game/MotionActor.h"
#include "game/PetController.h"
#include "game/Preload.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Weather.h"
#include "game/Wind.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/os.h"
#include "sdk/world.h"

#include <cassert>

void InitializeGame();
extern "C" {
void LoadCommonFaceAnimations();
void LoadWorldMapResources(u32 chapter, u32 season, u32 day, u8 room);
void LoadSavedDogResources();
void ReleaseSavedDogResources();
void ReleaseWorldMapResources();
void ReleaseSharedFaceAnimations();
void LoadChapterMotionSlots();
void ReleaseAllMotionSlots();
void LoadCharacterDesignData();
void ReleaseCharacterDesignData();
void LoadCatPalettes(s32);
void ReleaseCatPalettes(s32);
void GetPetActorAndModelIds(s32*, s32*, bool, s32);
void ResetDogMotionForChapter(DogMotionRecord*);
void ResetPetForChapter(PetSave*);
void GetSavedDogIds(s32*, s32*);
bool IsDogWithinActiveHours(MotionActor*);
void GetDogTargetId(MotionActor*, TargetId*);
void BeginTimedDogMotion(MotionActor*, s32, u32, u32);
void SelectNextCatMotion(PetController*);
const PetSpawn* GetSavedPetSpawn(s32);
void SetPetMotionState(PetController*, s32, u32, u32);
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
}

static void update(Task& pet, u32 events = 0) {
    assert(!pet.BeginUpdate(events) && !pet.Tick(events) && !pet.EndUpdate(events));
    gTasks->UpdateQueue::Clear();
}

static void checkDog(SaveGame& save, RuntimeState& runtime) {
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    {
        s32 id, actor;
        GetSavedDogIds(&id, &actor);
        MotionActor dog(id, actor);
        assert(dog.model->active && dog.model->id == 39);
        assert(dog.state == 37 && dog.variant == 1 && dog.mode == 4 && dog.animation == 6);
        assert(dog.pose.arrived && !dog.pose.collider && dog.time.ticks == gClock->ticks);
        assert(dog.position.x == dog.pose.position.x && dog.position.z == dog.pose.position.z);
        assert(!IsDogWithinActiveHours(&dog));
        update(dog);
        assert(save.rooms[39] == 1 && save.rooms[40] == 1 && save.positions[39].x == dog.position.x);
        TargetId target;
        GetDogTargetId(&dog, &target);
        assert(target.kind == -1);

        gClock->Set(0, 0, 0, 0, 6, 0, 0);
        gClock->AddMinutes(dog.delay);
        assert(IsDogWithinActiveHours(&dog));
        update(dog);
        assert(dog.state != 37);
        // Drive the exit explicitly because the wake-up motion depends on the weather.
        BeginTimedDogMotion(&dog, 36, 10, 10);
        const Vec home = dog.pose.position;
        assert(dog.variant == 1 && !dog.pose.arrived);
        for (int frame = 0; frame < 180 && dog.state == 36; ++frame) update(dog);
        assert(dog.state != 36 && !dog.variant && dog.pose.collider == &dog.collider);
        assert(home.x != dog.pose.position.x || home.z != dog.pose.position.z);
        BeginTimedDogMotion(&dog, 14, 5, 5);
        assert(!dog.pose.arrived);
        update(dog);
        assert(dog.state == 14);

        dog.pose.trackedId = 0;
        BeginTimedDogMotion(&dog, 22, 10, 10);
        assert(!dog.pose.arrived && dog.pose.direction.x == dog.pose.position.x - save.positions[0].x);
        dog.pose.trackedId = 0;
        BeginTimedDogMotion(&dog, 23, 10, 10);
        assert(dog.pose.arrived && dog.direction.z == save.positions[0].z - dog.pose.position.z);

        BeginTimedDogMotion(&dog, 27, 10, 10);
        assert(!dog.collider.enabled && dog.model->locked && runtime.carriedModel == dog.model->resources.model);
        BeginTimedDogMotion(&dog, 28, 10, 10);
        assert(dog.pose.position.x == save.positions[0].x && dog.pose.position.z == save.positions[0].z);
        update(dog);
        assert(dog.state == 17);
        dog.move.position.vector = home;
        dog.move.direction.vector = unitZ;
        BeginTimedDogMotion(&dog, 30, 10, 10);
        assert(dog.pose.arrived && dog.collider.enabled && dog.pose.collider == &dog.collider);

        // The path to the bowl and the last steps into the doghouse ignore collision.
        save.petFoodAvailable = true;
        BeginTimedDogMotion(&dog, 5, 10, 10);
        assert(!dog.pose.arrived && !dog.pose.collider && dog.pose.targetRoom == dog.pose.room);
        dog.pose.position = dog.pose.target;
        update(dog);
        assert(dog.state == 33);

        gClock->Set(0, 0, 0, 0, 23, 0, 0);
        BeginTimedDogMotion(&dog, 34, 10, 10);
        for (int frame = 0; frame < 240 && dog.state == 34; ++frame) update(dog);
        assert(dog.state == 35 && !dog.pose.collider);
        for (int frame = 0; frame < 240 && dog.state == 35; ++frame) update(dog);
        assert(dog.state == 37 && dog.variant && dog.pose.arrived);
    }
    assert(lowArenaAllocationCount == low && highArenaAllocationCount == high);
}

static void checkCat(SaveGame& save, RuntimeState& runtime) {
    save.catId = 43;
    LoadCatPalettes(save.catId);
    {
        s32 id, actor;
        GetPetActorAndModelIds(&id, &actor, true, 0);
        assert(id == 43 && actor == 60);
        PetController cat(id, actor, true, 0);
        assert(cat.model->active && cat.model->id == 43);
        assert(cat.state == 2 && cat.status.active && cat.status.field40 == &cat.object);
        update(cat);
        assert(save.rooms[43] == cat.room && save.positions[43].x == cat.position.x);
        SetPetMotionState(&cat, 20, 10, 10);
        assert(cat.status.position.x == save.positions[0].x && cat.status.position.z == save.positions[0].z);

        // Place the cat at the bowl with its feeding cooldown elapsed.
        cat.status.position = GetSavedPetSpawn(1)->position;
        cat.status.position.y = gMapWorld->RoomHeight(1, &cat.status.position);
        cat.elapsed = cat.limit;
        cat.expired = false;
        runtime.field3F4 = true;
        save.petFoodAvailable = true;
        runtime.field3F5 = false;
        SelectNextCatMotion(&cat);
        assert(cat.state == 17);
        update(cat);
        assert(cat.state == 25);

        SetPetMotionState(&cat, 18, 10, 10);
        const auto timer = cat.timer;
        update(cat, MinuteEvent);
        assert(cat.timer == timer + 1);
        assert(cat.position.x == save.positions[0].x && cat.position.z == save.positions[0].z);
        assert(save.positions[43].x == cat.position.x && save.positions[43].z == cat.position.z);
    }
    assert(save.pet.state == 18 && save.pet.timer == 1 && !save.pet.status.field40);
    ReleaseCatPalettes(save.catId);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    SceneController scenes;
    Scene scene(4);
    scenes.current = &scene;
    scenes.currentScene = 4;
    scenes.currentMode = 1;
    AwlCreateOcclusionManager("pets", 1);
    FileUpdater updater;
    PreloadManager preloads;
    SelectFileUpdate(gFileUpdater, 0);
    updater.Start();
    for (int i = 0; i < 10000 && !IsFileUpdateDone(&updater); ++i) {
        gTasks->BeginUpdate(0);
        gTasks->DrawQueue::Clear();
        awl::os::waitForRetrace();
        AdvanceFrame();
    }
    assert(IsFileUpdateDone(&updater));
    updater.Finish();
    DayTimer day;
    gDayTimer = &day;
    Weather weather;
    Wind::Manager wind;
    SaveGame save;
    RuntimeState runtime;
    AwlCreateEraseManager("pets", 1);
    EventManager events;
    ResidentSlots slots;
    FileBuffer memory;
    ResourceArchive chapter;
    gLoadQueue->Reset();
    gLoadQueue->ReadCompressed("mainchapter0.arc.clz", &memory);
    gLoadQueue->Wait();
    assert(chapter.Open(memory.buffer));
    assert(gArchives->Mount(&chapter));
    LoadChapterMotionSlots();
    LoadCharacterDesignData();
    LoadCommonFaceAnimations();
    LoadWorldMapResources(0, 0, 0, 0);
    gMapWorld->LoadField();
    save.dogId = 39;
    LoadSavedDogResources();
    save.rooms[0] = 1;
    save.positions[0] = {168.0f, 0.0f, 121.0f};
    gClock->Set(0, 0, 0, 0, 5, 0, 0);
    ResetDogMotionForChapter(&save.dogMotion);
    ResetPetForChapter(&save.pet);
    assert(save.dogMotion.minutes == 0 && save.dogMotion.minuteLimit == 5);
    assert(save.pet.timer == 0 && save.pet.interval == 5);
    assert(save.dogMotion.state == 2 && save.pet.state == 2);

    checkDog(save, runtime);
    checkCat(save, runtime);

    ReleaseSavedDogResources();
    gMapWorld->Release();
    ReleaseWorldMapResources();
    ReleaseCharacterDesignData();
    ReleaseSharedFaceAnimations();
    ReleaseAllMotionSlots();
    gArchives->Unmount(&chapter);
    chapter.Close();
    memory.Release();
    gDayTimer = nullptr;
}
