#include "game/Camera.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"
#include "wlp2/states/DigGroundStates.h"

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

struct DigGroundManager : Task {
    s32 count;
    s32 chapter;
    DigTile* tiles;
};

namespace Hybrid {
struct Plant;
struct Character;
}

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
extern u8* gSaveGame;
extern Camera* gCameraAlias;

s32 ForwardDugTileEvent(DigGroundStates* tile, StateEvent* event) {
    return HandleDigTileEvent(tile, event);
}

void ClearDigGroundTiles(DigGroundManager* manager) {
    if (manager->tiles) {
        __destroy_new_array(manager->tiles, &DestroyDigTile);
        manager->tiles = NULL;
    }
    manager->count = 0;
    manager->chapter = 0;
}

void UpdateDigReportStatus(DigGroundManager*) {
    ResidentSave* resident = FindSavedResident(gSaveGame, 6);
    s32 task = Field<u8>(resident, 6);
    if (task == 3 && resident->location != 0xA2) {
        SetReportResult(&Field<ReportRecord>(gSaveGame, 0x14C04), 2);
    }
    if (Field<s32>(gSaveGame, 0x2A2A8) != 0x28) {
        SetReportResult(&Field<ReportRecord>(gSaveGame, 0x14C04), 3);
    }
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
    DrawActorDisplay(Field<Hybrid::Character*>(plant, 0xBC));
    return 0;
}
}
