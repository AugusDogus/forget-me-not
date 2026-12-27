#include "game/SeedMaker.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Scene.h"
#include "game/RoomActors.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

struct ChapterPoint {
    s32 location;
    Vec position;
    Vec direction;
    s32 field1C;
};

struct PlacementMessage {
    s32 sender;
    s32 kind;
    ChapterPoint* point;
    s32 item;
    s32 target;
    s32 group;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 radius;

    PlacementMessage(s32 target, ChapterPoint* point)
        : sender(0), kind(31), point(point), item(0), target(target), group(-1), field18(-1),
          field1C(0), position(origin), radius(0.0f) {}

    virtual ~PlacementMessage() {}
};

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
extern u8* gRuntimeState;
#endif
extern void* gCropField;
extern void* gFieldManager;
extern SceneController* gSceneController;
extern u32 lbl_803469D8;
extern void (*lbl_802981B0[6])();
void ScheduleWeatherChanges(Weather*, s32);
void InitializeRegionalForecasts(Weather*);
#ifdef AWL_HOST
PlayerStatus* ResetPlayerStatusGauges(PlayerStatus*);
#else
void AdvanceChapterEventFlags(void*);
void InitializeChildSchedule(void*, GameClock*);
void ResetPlayerStatusGauges(void*);
#endif
void InitializeChapterResidents(RoomActors*, u32);
void ResetCropFieldRecords(void*, u32);
void InitializeGrassForChapter(void*, u32);
void ResetDogMotionForChapter(void*);
void ResetPetForChapter(void*);
s32 SendActorMessage(PlacementMessage*);

void InitializeChapter(u32 chapter) {
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
#else
    u8* save = gSaveGame;
#endif
    GameClock* const clock = gClock;
    clock->Set(chapter, 0, 0, 0, 0, 0, 0);
    Weather* const weather = gWeather;
    ScheduleWeatherChanges(weather, 4);
    InitializeRegionalForecasts(weather);
    clock->AddHours(5);
#ifdef AWL_HOST
    AdvanceChapterEventFlags(&save->eventFlags);
    InitializeChildSchedule(&save->schedule, *clock);
    gRuntimeState->field3F8 = NextRandom() % (lbl_803469D8 + 1) + 44;
    if (chapter >= 1) {
        save->flag299AD = static_cast<u32>(save->money.amount.value) < 10000;
        FinishAllSeedMakerSlots(&save->seedMaker);
    }

    Vec position = {-1.0f, 0.0f, -5.2f};
    save->rooms[0] = 3;
    save->positions[0] = position;
    save->directions[0] = unitZ;
    ResetPlayerStatusGauges(&save->player);
    save->player.carried = 0;
    gRuntimeState->field3F2 = false;
#else
    AdvanceChapterEventFlags(save + 0x12078);
    InitializeChildSchedule(save + 0x29A08, clock);

    u8* state = gRuntimeState;
    Field<u32>(state, 0x3F8) = NextRandom() % (lbl_803469D8 + 1) + 44;
    if (chapter >= 1) {
        if (Field<u32>(save, 0x11A18) >= 10000) {
            Field<bool>(save, 0x299AD) = false;
        } else {
            Field<bool>(save, 0x299AD) = true;
        }
        FinishAllSeedMakerSlots(&Field<SeedMaker>(gSaveGame, 0x14F8));
    }

    Vec position = {-1.0f, 0.0f, -5.2f};
    Field<s32>(save, 0x2A290) = 3;
    Field<Vec>(save, 0x29C78) = position;
    Field<Vec>(save, 0x29F84) = unitZ;
    ResetPlayerStatusGauges(save + 0x11B80);
    if (Field<s32>(save, 0x11CC8) != 0) {
        Field<s32>(save, 0x11CC8) = 0;
    }
    Field<bool>(gRuntimeState, 0x3F2) = false;
#endif
    lbl_802981B0[chapter]();

    InitializeChapterResidents(roomActors, chapter);
    ResetCropFieldRecords(gCropField, chapter);
    InitializeGrassForChapter(gFieldManager, chapter);
#ifdef AWL_HOST
    if (gSaveGame->dogId != -1) {
        ResetDogMotionForChapter(&gSaveGame->dogMotion);
    }
    if (gSaveGame->catId != -1) {
        ResetPetForChapter(&gSaveGame->pet);
    }
#else
    if (Field<s32>(gSaveGame, 0x29A60) != -1) {
        ResetDogMotionForChapter(gSaveGame + 0x14DE4);
    }
    if (Field<s32>(gSaveGame, 0x29A64) != -1) {
        ResetPetForChapter(gSaveGame + 0x14D50);
    }
#endif
}

void ResetChapterStartScene(u32 chapter) {
#ifndef AWL_HOST
    u8* save = gSaveGame;
#endif
    GameClock* const clock = gClock;
    clock->Set(0, 0, 0, 0, 0, 0, 0);
    ScheduleWeatherChanges(gWeather, 4);
    InitializeRegionalForecasts(gWeather);
    clock->Set(chapter, 0, 0, 0, 5, 0, 0);
    gSceneController->Request(6, 3, false);
#ifdef AWL_HOST
    gSaveGame->flag299A9 = true;
#else
    Field<bool>(save, 0x299A9) = true;
#endif

    Vec position = {-1.0f, 0.0f, -5.2f};
    ChapterPoint point = {3, position, unitZ};
    PlacementMessage message(1, &point);
    SendActorMessage(&message);
}
}
