#include "game/Field.h"
#include "game/IdMapController.h"

struct EffectArchive;

extern "C" {
s32 GetMapPathFileIndex(u32 map);
const IdResource* LoadRoomPathResource(EffectArchive*, s32);
void BindRouteMapData(IdMapController*, const IdResource*);
extern EffectArchive* gPathDataArchive;
extern void* gSaveGame;

bool HasOrderNoticeFlag(void*, s32 index) {
    u32 flags = Field<u32>(gSaveGame, 0x11AFC);
    return (flags & (1U << index)) != 0;
}

void SetRouteMap(IdMapController* self, s32 map) {
    self->map = map;
    EffectArchive* archive = gPathDataArchive;
    BindRouteMapData(self, LoadRoomPathResource(archive, GetMapPathFileIndex(map)));
}
}
