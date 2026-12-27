#ifndef GAME_MAP_WATER_H
#define GAME_MAP_WATER_H

#include "game/Task.h"

struct GplResource;
struct ObjectTreeData;

struct MapWater : Task {
    MapWater();
    virtual ~MapWater();
    s32 BeginUpdate(u32);
    s32 LateUpdate(u32);
    s32 Draw(u32);

    void Load(ObjectTreeData* data, GplResource* resource);
    void DrawTree(ObjectTreeData* data, bool foam);
    void Unload();
    void CreateEffects();
    void ReleaseEffects();

    ObjectTreeData* tree;
};

#endif
