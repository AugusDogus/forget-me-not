#include "game/Field.h"
#include "game/IdMapController.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct EffectArchive;

extern "C" {
s32 GetMapPathFileIndex(u32 map);
const IdResource* LoadRoomPathResource(EffectArchive*, s32);
void BindRouteMapData(IdMapController*, const IdResource*);
extern EffectArchive* gPathDataArchive;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

bool HasOrderNoticeFlag(void*, s32 index) {
#ifdef AWL_HOST
    u32 flags = gSaveGame->animalOrders.data.flags;
#else
    u32 flags = Field<u32>(gSaveGame, 0x11AFC);
#endif
    return (flags & (1U << index)) != 0;
}

void SetRouteMap(IdMapController* self, s32 map) {
    self->map = map;
    EffectArchive* archive = gPathDataArchive;
    BindRouteMapData(self, LoadRoomPathResource(archive, GetMapPathFileIndex(map)));
}
}
