#include "game/Camera.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/Task.h"
#include "wlp2/DigTile.h"

DigMapObject::DigMapObject(s32 first, s32 second, s32 third)
    : DigObjectLink<0>(first), DigObjectLink<1>(second), DigObjectLink<2>(third) {}

struct DigGroundManager;
extern "C" DigGroundManager* gDigGroundManager;

struct DigGroundManager : Task, Singleton<DigGroundManager, &gDigGroundManager> {
    DigGroundManager();
    ~DigGroundManager();
    s32 BeginUpdate(u32);
    s32 Draw(u32);

    s32 count;
    s32 chapter;
    DigTile* tiles;
};

extern "C" {
extern u8* gSaveGame;
s16 digCounts[6] = {12, 24, 46, 93, 93, 123};
void CalculateDigItemChances(s32);
void InitializeDigTile(DigTile*, s32);
void UpdateDigTile(DigTile*, u32);
void ClearDigGroundTiles(DigGroundManager*);
void UpdateDigReportStatus(DigGroundManager*);
void DrawDigTileOutline(const Vec*, MtxPtr);
MtxPtr GetCameraView(Camera*);
}

DigGroundManager::DigGroundManager() : Singleton<DigGroundManager, &gDigGroundManager>(this) {
    tiles = NULL;
    count = 0;
    chapter = 0;
}

DigGroundManager::~DigGroundManager() {
    ClearDigGroundTiles(this);
}

extern "C" {
void InitializeDigGroundForChapter(DigGroundManager* self, s32 chapter) {
    s32 count = digCounts[chapter];
    self->count = 0;
    self->chapter = 0;
    self->chapter = chapter;
    self->count = count;
    CalculateDigItemChances(chapter);
    if (self->tiles) {
        delete[] self->tiles;
    }
    self->tiles = new ("ObjectDigGroundManager.cpp", 87) DigTile[count];
    for (s32 i = 0; i < count; ++i) {
        InitializeDigTile(&self->tiles[i], i);
    }
}
}

s32 DigGroundManager::BeginUpdate(u32 events) {
    if (Field<u8>(gSaveGame, 0x14D35)) {
        UpdateDigReportStatus(this);
        DigTile* activeTiles = tiles;
        s32 activeCount = count;
        for (s32 i = 0; i < activeCount; ++i) {
            UpdateDigTile(&activeTiles[i], events);
        }
        gTasks->DrawQueue::Register(this, 0x8001);
    }
    return 0;
}

extern "C" {
void DrawActiveDigTileOutlines(DigGroundManager* self) {
    if (Field<u8>(gSaveGame, 0x14D35)) {
        DigTile* tile;
        DigTile* tiles = self->tiles;
        s32 count = self->count;
        for (s32 i = 0; i < count; ++i) {
            tile = &tiles[i];
            if (tile->active) {
                DrawDigTileOutline(&tile->position, GetCameraView(gCamera));
            }
        }
    }
}
}
