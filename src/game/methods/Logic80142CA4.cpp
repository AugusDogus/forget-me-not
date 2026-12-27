#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/Camera.h"
#include "game/ObjectTree.h"

struct PointCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    PointCursor() : depth(-1) {}

    void Begin(ObjectNode* root) {
        depth = 0;
        stack[0].node = root;
        stack[0].branch = 0;
        offset = 0;
    }

    void Push(ObjectNode* node) {
        ++depth;
        stack[depth].node = node;
        stack[depth].branch = 0;
    }

    ObjectNode* Current() const {
        if (depth < 0) {
            return 0;
        }
        return stack[depth].node;
    }

    void Pop() {
        ObjectNode* node = stack[depth].node;
        if (node->Leaf()) {
            offset += node->count;
        }
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
    }

    void Skip() {
        if (depth < 0) {
            return;
        }
        offset += stack[depth].node->count;
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
        Next();
    }

    void Next() {
        while (depth >= 0) {
            Frame& frame = stack[depth];
            while (frame.branch < 4) {
                ObjectNode* child = frame.node->Child(frame.branch);
                if (child) {
                    Push(child);
                    return;
                }
                ++frame.branch;
            }
            Pop();
        }
    }
};

struct PointBounds {
    Vec center;
    f32 radius, height, radiusXZ;

    PointBounds() {}

    void Set(f32, f32, f32, f32, f32, f32);
    void Transform(const Mtx transform);
};

extern "C" {
void PSMTXTrans(Mtx, f32, f32, f32);
extern GXColor starDrawColors[8];
extern GXTexObj* starTextures;
extern u8* starPointSizes;
extern void* gOcclusionManager;
Vec* GetCameraPosition(Camera*);
bool AreBoundsInFrustum(void*, const PointBounds*);
}

template <bool textured> void DrawPoints(void*, ObjectTree* tree) {
    PointCursor cursor;
    Mtx translation;
    PointBounds bounds;
    Vec eye = *GetCameraPosition(gCamera);
    PSMTXTrans(translation, eye.x, eye.y, eye.z);
    cursor.Begin(&tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        bounds.Set(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                   node->bounds[1].y, node->bounds[1].z);
        bounds.Transform(translation);
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
            cursor.Skip();
        } else {
            if (cursor.stack[cursor.depth].node->Leaf()) {
                u32 start = cursor.offset;
                u32 index;
                const ObjectPosition* point;
                for (u32 i = 0; i < node->count; ++i) {
                    const ObjectPosition* positions = node->positions;
                    point = &positions[i];
                    index = i;
                    index += start;
                    if (textured) {
                        GXLoadTexObj(&starTextures[point->id], GX_TEXMAP0);
                        GXSetPointSize(starPointSizes[point->id], GX_TO_ONE);
                    }
                    GXSetTevColor(GX_TEVREG0, starDrawColors[index % 8]);
                    GXBegin(GX_POINTS, GX_VTXFMT0, 1);
                    GXPosition3f32(point->position.x, point->position.y, point->position.z);
                    GXEnd();
                }
            }
            cursor.Next();
        }
    }
}

template void DrawPoints<true>(void*, ObjectTree*);
template void DrawPoints<false>(void*, ObjectTree*);
