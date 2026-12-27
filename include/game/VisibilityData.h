#ifndef GAME_VISIBILITY_DATA_H
#define GAME_VISIBILITY_DATA_H

#include "dolphin/mtx.h"

struct VisibilityNode {
    s16 x, z;
    s16 children[4];
    s16 count;
    s16 first;
};

struct VisibilityVertex {
    s16 x, y, z;

    void Get(Vec* v) const {
        v->x = 0.1f * x;
        v->y = 0.1f * y;
        v->z = 0.1f * z;
    }
};

struct VisibilityCell {
    s32 count;
    VisibilityVertex vertices[4];

    void Get(u32 i, Vec* result) const {
        const VisibilityVertex& vertex = vertices[i];
        vertex.Get(result);
    }
};

struct VisibilityData {
    u32 count;
    const VisibilityCell* cells;
    const u8* distances;
    const VisibilityNode* nodes;
    const u8* indices;
    Vec min, max;
    f32 field2C;
    u32 field30;
};

extern "C" const VisibilityData lbl_80281FAC;

#endif
