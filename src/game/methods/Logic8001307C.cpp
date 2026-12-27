#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/Scene.h"
#include "game/RoomActors.h"
#include "game/LoadQueue.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

struct AnimalActors;

#ifndef AWL_HOST
struct AnimalSave {
    u8 field00[0x2A290];
    s32 location[65];

    s32 Location(s32 index) const {
        return location[index];
    }
};
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gRuntimeState;
extern AnimalSave* gSaveGame;
#endif
extern SceneController* gSceneController;
extern AnimalActors* gAnimalActors;
extern void* gWildPlantManager;
extern void* gFieldManager;
extern void* gCropField;
extern void* gResidentManager;
extern void* gEventManager;
extern FileBuffer lbl_80349018;
extern ResourceArchive lbl_802E8F40;
extern u32 lbl_803469D0;

void UpgradeChapterTools(u32 chapter);
void DestroyResidentActors(RoomActors*);
void UnloadGrassField(void*);
void ReleaseCropField(void*);
void DestroyAllAnimalActors(AnimalActors*);
void ClearWildPlants(void*);
void FreeAnimalModelStorage(void*);
void ReleaseCharacterDesignData();
void ReleaseSharedFaceAnimations();
void ReleaseAllMotionSlots();
void UnloadChapterEventArchives(void*);
void ReleaseScenePetTextures(s32, s32);
void SetTimeToNextChapter(GameClock*);
void InitializeChapter(u32);
int sprintf(char*, const char*, ...);
bool QueueCompressedFileRead(LoadQueue*, const char*, FileBuffer*, FileManager::Source);
void LoadChapterMotionSlots();
void LoadCharacterDesignData();
void LoadCommonFaceAnimations();
void QueueBarnAnimalPalettes();
void LoadPendingLivestockPalettes();
void AllocateAnimalModelStorage(void*);
#ifdef AWL_HOST
void CreateResidentActors(RoomActors*, s32);
#else
void CreateResidentActors(RoomActors*, bool);
#endif
void LoadScenePetTextures(s32, s32);
void LoadGrassField(void*);
void InitializeCropField(void*);
void RestoreAnimalActors(AnimalActors*);
void PopulateWildPlants(void*, u32);
void LoadCurrentChapterEvents(void*);
void PrepareChapterOpening(SceneController*);
s32 GetHorseId(void*);
void MoveAnimalToBarnStall(void*, s32);
#ifdef AWL_HOST
BirdData* FindBirdRecordById(AnimalData*, s32, s32);
#else
u8* FindBirdRecordById(void*, s32, s32);
#endif
u8 IsGameTimeUnset(void*);
s32 ResolveEventActorId(s32 actor);
void PlaceBirdAtCoopSpawn(AnimalActors*, s32);

#ifndef AWL_HOST
static inline u8 HasAssignment(u8* record) {
    return IsGameTimeUnset(record + 0xA0) ? 0 : 1;
}
#endif

static inline void LoadChapter(u32 chapter) {
    FileManager* files = gFiles;
    LoadQueue* queue = gLoadQueue;
    char path[32];
    queue->Reset();
    sprintf(path, "mainchapter%d.arc.clz", chapter);
    if (files->Exists(path, FileManager::Automatic)) {
#ifdef AWL_HOST
        queue->ReadCompressed(path, &lbl_80349018);
#else
        QueueCompressedFileRead(queue, path, &lbl_80349018, FileManager::Automatic);
#endif
    }
    queue->Wait();
    lbl_802E8F40.Open(lbl_80349018.buffer);
    gArchives->Mount(&lbl_802E8F40);
}

s32 UpdateChapterTransitionScene() {
#ifdef AWL_HOST
    RuntimeState* const state = gRuntimeState;
    SceneController* const scene = gSceneController;
    s32 mode = state->field568;
#else
    u8* const state = gRuntimeState;
    s32 mode;
    SceneController* const scene = gSceneController;
    mode = Field<s32>(state, 0x568);
#endif
    AnimalActors* const animalActors = gAnimalActors;
    void* const overlay = gWildPlantManager;
    GameClock* const clock = gClock;
    u32 chapter = clock->Chapter();
    if (mode == 0) {
        UpgradeChapterTools(chapter);
    }

    DestroyResidentActors(roomActors);
    UnloadGrassField(gFieldManager);
    ReleaseCropField(gCropField);
    DestroyAllAnimalActors(animalActors);
    ClearWildPlants(overlay);
    FreeAnimalModelStorage(gResidentManager);
    ReleaseCharacterDesignData();
    ReleaseSharedFaceAnimations();
    ReleaseAllMotionSlots();
    UnloadChapterEventArchives(gEventManager);
    ReleaseScenePetTextures(0, 43);
    if (lbl_80349018.buffer) {
        gArchives->Unmount(&lbl_802E8F40);
        lbl_802E8F40.Close();
        lbl_80349018.Release();
    }

#ifdef AWL_HOST
    if (state->field56C) {
#else
    if (Field<bool>(state, 0x56C)) {
#endif
        scene->Request(1, false);
        return 0;
    }
    if (mode == 0) {
        SetTimeToNextChapter(clock);
        chapter = clock->Chapter();
    }
    if (clock->PastLastChapter()) {
        scene->Request(45, false);
        return 0;
    }
    if (mode == 1 || mode == 0) {
        InitializeChapter(chapter);
    }

    LoadChapter(chapter);

    LoadChapterMotionSlots();
    LoadCharacterDesignData();
    LoadCommonFaceAnimations();
    QueueBarnAnimalPalettes();
    LoadPendingLivestockPalettes();
    AllocateAnimalModelStorage(gResidentManager);
#ifdef AWL_HOST
    CreateResidentActors(roomActors, mode == 2 && !state->field594);
#else
    CreateResidentActors(roomActors, mode == 2 && !Field<bool>(state, 0x594));
#endif
    LoadScenePetTextures(0, 43);
    LoadGrassField(gFieldManager);
    InitializeCropField(gCropField);
#ifdef AWL_HOST
    state->field3F8 = NextRandom() % (lbl_803469D0 + 1) + 44;
#else
    Field<u32>(state, 0x3F8) = NextRandom() % (lbl_803469D0 + 1) + 44;
#endif
    RestoreAnimalActors(animalActors);
    PopulateWildPlants(overlay, clock->Season());
    LoadCurrentChapterEvents(gEventManager);

    if (mode == 1 || mode == 0) {
        PrepareChapterOpening(scene);
#ifdef AWL_HOST
        SaveGame* const save = gSaveGame;
        MoveAnimalToBarnStall(&save->barn, GetHorseId(&save->animals));
        AnimalActors* manager = gAnimalActors;
        for (s32 id = 57; id <= 64; ++id) {
            if (save->rooms[id] == 1) {
                BirdData* record = FindBirdRecordById(&save->animals, 1, id);
                if (record && record->variant == 1 && !IsGameTimeUnset(&record->incubationTimer)) {
#else
        AnimalSave* const save = gSaveGame;
        MoveAnimalToBarnStall(&save->field00[0x123D0], GetHorseId(&save->field00[0x27E60]));
        u8* animals = &save->field00[0x27E60];
        AnimalActors* manager = gAnimalActors;
        for (s32 id = 57; id <= 64; ++id) {
            if (save->Location(id) == 1) {
                u8* record = FindBirdRecordById(animals, 1, id);
                if (record && Field<s32>(record, 4) == 1 && HasAssignment(record)) {
#endif
                    continue;
                }
                PlaceBirdAtCoopSpawn(manager, ResolveEventActorId(id));
            }
        }
    } else {
#ifdef AWL_HOST
        scene->Request(6, gSaveGame->rooms[0], false);
    }
    state->field568 = 0;
#else
        scene->Request(6, gSaveGame->Location(0), false);
    }
    Field<s32>(state, 0x568) = 0;
#endif
    return 0;
}
}
