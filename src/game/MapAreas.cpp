#include "game/MapWorld.h"

struct MapArea {
    f32 minX, minZ, maxX, maxZ;
};

extern const MapArea farmAreas[8] = {
    {160.1922f, 133.8674f, 165.5f, 139.3416f},
    {174.3066f, 127.6119f, 182.2824f, 133.3874f},
    {191.3605f, 132.0533f, 196.6947f, 137.4548f},
    {171.3841f, 111.1723f, 179.6926f, 119.4504f},
    {192.5f, 111.2958f, 198.6558f, 119.4505f},
    {216.462f, 113.3336f, 227.7502f, 128.4308f},
    {177.9514f, 146.3801f, 181.0842f, 149.4342f},
    {162.3342f, 108.6611f, 171.8279f, 119.1735f},
};

bool MapWorld::InNorthArea(s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (point->x < 178.0f || 181.9f < point->x) {
        return false;
    }
    if (point->z < 141.0f || 145.9f < point->z) {
        return false;
    }
    return true;
}

bool MapWorld::InFarm(s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (point->x < 157.0f || 230.0f < point->x) {
        return false;
    }
    if (point->z < 100.0f || 158.8f < point->z) {
        return false;
    }
    return true;
}

s32 MapWorld::FarmSide(s32 room, const Vec* point) {
    if (room != 1) {
        return 2;
    }
    if (point->x < 157.0f) {
        return 1;
    }
    if (158.8f < point->z) {
        return 0;
    }
    return 2;
}

bool MapWorld::InWestArea(s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (point->x < 135.0f || 143.0f < point->x) {
        return false;
    }
    if (point->z < 102.0f || 109.0f < point->z) {
        return false;
    }
    return true;
}

bool MapWorld::InArea(s32 room, const Vec* point, u32 mask) {
    if (room != 1) {
        return false;
    }
    const MapArea* area;
    for (s32 i = 0; i < 8; ++i) {
        if (!(mask & (1 << i))) {
            continue;
        }
        area = &farmAreas[i];
        if (point->x < area->minX || point->x > area->maxX) {
            continue;
        }
        if (point->z < area->minZ || point->z > area->maxZ) {
            continue;
        }
        return true;
    }
    return false;
}

bool MapWorld::OutsideAreas(s32 room, const Vec* point) {
    switch (room) {
    case 1: return !InArea(room, point, 0xFF);
    case 9: return true;
    default: return false;
    }
}

s32 MapWorld::CameraRegion(s32 room, const Vec* point) {
    if (room != 1) {
        return -1;
    }
    if (171.0f <= point->x && point->x <= 180.0f &&
        111.0f <= point->z && point->z <= 118.0f) {
        return 0;
    }
    if (192.0f <= point->x && point->x <= 199.0f &&
        111.0f <= point->z && point->z <= 120.0f) {
        return 1;
    }
    if (216.0f <= point->x && point->x <= 229.0f &&
        112.0f <= point->z && point->z <= 130.0f) {
        return 2;
    }
    return -1;
}
