#include "game/Camera.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#include "wlp2/states/DigGroundStates.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp2/DigTile.h"
#include "wlp2/HybridPlant.h"
#endif

void ScheduledTask::Unlink() {
    Detach();
}

void DrawTask::Unlink() {
    Detach();
}

void UpdateTask::Unlink() {
    Detach();
}

struct DigTile;
struct ReportRecord;
struct RoomObject;
struct RoomList;
struct ParticleManager;

#ifndef AWL_HOST
struct DigGroundManager : Task {
    s32 count;
    s32 chapter;
    DigTile* tiles;
};
#endif

#ifndef AWL_HOST
namespace Hybrid {
struct Plant;
struct Character;
}
#endif

extern "C" {
void __destroy_new_array(void*, void (*)(void*, s32));
void DestroyDigTile(void*, s32);
s32 HandleDigTileEvent(DigGroundStates*, StateEvent*);
ResidentSave* FindSavedResident(void*, s32);
void DrawActorDisplay(Hybrid::Character*);
void DeleteAnimalActors(RoomList*);
void SetReportResult(ReportRecord*, s32);
MtxPtr GetCameraView(Camera*);
void DrawParticleSystem(ParticleManager*, MtxPtr, u32);
extern ParticleManager* gParticleManager;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern Camera* gCameraAlias;

s32 ForwardDugTileEvent(DigGroundStates* tile, StateEvent* event) {
    return HandleDigTileEvent(tile, event);
}

void ClearDigGroundTiles(DigGroundManager* manager) {
    if (manager->tiles) {
#ifdef AWL_HOST
        delete[] manager->tiles;
#else
        __destroy_new_array(manager->tiles, &DestroyDigTile);
#endif
        manager->tiles = NULL;
    }
    manager->count = 0;
    manager->chapter = 0;
}

void UpdateDigReportStatus(DigGroundManager*) {
#ifdef AWL_HOST
    ResidentSave* resident = SavedResident(gSaveGame, 6);
    if (resident->taskType == 3 && resident->location != 0xA2) {
        SetReportResult(&gSaveGame->report, 2);
    }
    if (gSaveGame->rooms[6] != 40) {
        SetReportResult(&gSaveGame->report, 3);
    }
#else
    ResidentSave* resident = FindSavedResident(gSaveGame, 6);
    s32 task = Field<u8>(resident, 6);
    if (task == 3 && resident->location != 0xA2) {
        SetReportResult(&Field<ReportRecord>(gSaveGame, 0x14C04), 2);
    }
    if (Field<s32>(gSaveGame, 0x2A2A8) != 0x28) {
        SetReportResult(&Field<ReportRecord>(gSaveGame, 0x14C04), 3);
    }
#endif
}

void DeleteRoomObjectEntries(RoomObject* room) {
    DeleteAnimalActors(&Field<RoomList>(room, 0x9C));
}

s32 DrawRoomParticles(RoomObject*, u32) {
    ParticleManager* particles = gParticleManager;
    DrawParticleSystem(particles, GetCameraView(gCameraAlias), 0xFFFF);
    return 0;
}

s32 DrawHybridPlant(Hybrid::Plant* plant, u32) {
#ifdef AWL_HOST
    DrawActorDisplay(plant->character);
#else
    DrawActorDisplay(Field<Hybrid::Character*>(plant, 0xBC));
#endif
    return 0;
}
}
