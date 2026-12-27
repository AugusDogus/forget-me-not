#include "game/MapWorld.h"
#include "game/MapResources.h"
#include "game/Geometry.h"
#include "game/VectorMath.h"

void MapWorld::Measure(AreaResult* result, const SoundRegion* area, s32 mode,
                       CollisionRecord* geometry, Vec* point, f32 margin) {
    // The caller only consumes the weight inside a region. The GameCube
    // implementation leaves it unspecified in both other zones.
    AreaResult local;
#ifndef __MWERKS__
    local.zone = AreaResult::Outside;
    local.weight = 0.0f;
#endif
    switch (mode) {
    case 0: {
        f32 x = area->center.x - point->x;
        f32 z = area->center.z - point->z;
        f32 distance = SquareRoot(x * x + z * z);
        if (distance <= area->radius) {
            local.zone = AreaResult::Inside;
            local.weight = 1.0f - distance / area->radius;
        } else if (distance <= area->radius + margin) {
            local.zone = AreaResult::Near;
        } else {
            local.zone = AreaResult::Outside;
        }
        break;
    }
    case 1: {
        Vec triangle[3];
        if (geometry->Locate(point, triangle)) {
            local.zone = AreaResult::Inside;
            local.weight = TriangleHeight(triangle, point) / 100.0f;
            if (local.weight < 0.0f) local.weight = 0.0f;
            if (local.weight > 1.0f) local.weight = 1.0f;
        } else if (geometry->Distance(point, CollisionRecord::AllSurfaces) <= margin) {
            local.zone = AreaResult::Near;
        } else {
            local.zone = AreaResult::Outside;
        }
        break;
    }
    case 2: {
        f32 distance = geometry->Distance(point, CollisionRecord::AllSurfaces);
        if (distance == 0.0f) {
            local.zone = AreaResult::Inside;
            local.weight = 1.0f;
        } else if (distance <= margin) {
            local.zone = AreaResult::Near;
        } else {
            local.zone = AreaResult::Outside;
        }
        break;
    }
    case 3: {
        f32 distance = geometry->Distance(point, CollisionRecord::AllSurfaces);
        if (distance == 0.0) {
            local.zone = AreaResult::Inside;
            local.weight = 1.0f;
        } else if (distance <= margin) {
            local.zone = AreaResult::Near;
        } else {
            local.zone = AreaResult::Outside;
        }
        break;
    }
    }
    *result = local;
}

void MapWorld::SoundLevel(Vec* point, u32 sound, AreaResult* result) {
    result->zone = AreaResult::Outside;
    result->weight = 0.0f;
    MapSoundTable* table = gMapResources->Sounds();
    if (!table) return;
    for (u32 i = 0; i < table->count; ++i) {
        if (table->rows[i].id != sound) continue;
        AreaResult level;
        CollisionRecord* geometry = gMapResources->Collision(i, 2);
        Measure(&level, &table->regions[i], table->rows[i].flag, geometry, point, 5.0f);
        switch (level.zone) {
        case AreaResult::Outside:
            break;
        case AreaResult::Near:
            if (result->zone == AreaResult::Outside) result->zone = AreaResult::Near;
            break;
        case AreaResult::Inside:
            result->zone = AreaResult::Inside;
            result->weight += level.weight;
            if (result->weight > 1.0f) result->weight = 1.0f;
            break;
        }
    }
}
