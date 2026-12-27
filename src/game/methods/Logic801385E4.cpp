#include "game/Geometry.h"
#include "game/ObjectTree.h"
#include "game/Random.h"
#include "game/Task.h"
#include "game/Texture.h"

struct LeafTree : ObjectTree {
    explicit LeafTree(void* source);
    virtual ~LeafTree();

    ObjectNode* Root() {
        return &data->root;
    }

    u8 Flag(s32 index) const {
        return flags[index];
    }

    u8* flags;
};

struct LeafCandidate {
    const ObjectPosition* point;
    u32 index;
};

struct LeafFile;
struct LeafParticle;
struct LeafNode;

struct LeafPool {
    LeafPool() : nodes(NULL) {}

    virtual ~LeafPool();

    IntrusiveList<LeafParticle> active;
    IntrusiveList<LeafParticle> free;
    LeafNode* nodes;
    u32 count;
};

struct LeafEffect : Task {
    LeafEffect();
    virtual ~LeafEffect();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 LateUpdate(u32 events);

    LeafPool pool;
    LeafFile* file;
    LeafTree* tree;
    TexturePalette* palette;
    u32 spawnTimer;
    LeafCandidate* candidates;
};

extern "C" {
f64 sin(f64);
f64 cos(f64);
}

static inline f32 RandomAngle() {
    return (s32)(NextRandom() % 62832) / 10000.0f;
}

extern "C" void SpawnLeafParticle(LeafEffect* self, u32 index, f32 x, f32 z, f32 y, f32 floor,
                            u32 texture);

struct LeafCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    LeafCursor() : depth(-1) {}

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

inline Bounds::Bounds(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    Set(x1, y1, z1, x2, y2, z2);
}

static inline f32 Cos(f32 v) {
    return (f32)cos(v);
}

static inline f32 Sin(f32 v) {
    return (f32)sin(v);
}

struct OcclusionManager;
extern "C" {
extern OcclusionManager* gOcclusionManager;
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
#ifdef AWL_HOST
bool AwlInOriginalFrustum(const Bounds*);
#endif

void TrySpawnRandomLeaf(LeafEffect* self) {
    if ((s32)self->tree->data->format != ObjectTreeData::Positions) {
        return;
    }
    LeafCursor cursor;
    u32 count = 0;
    cursor.Begin(self->tree->Root());
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                      node->bounds[1].y, node->bounds[1].z);
#ifdef AWL_HOST
        // The candidate list determines when this effect consumes the shared
        // gameplay RNG. Keep its spawn simulation independent of the display.
        if (!AwlInOriginalFrustum(&bounds)) {
#else
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
#endif
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            u32 offset = cursor.offset;
            for (u32 i = 0; i < node->count; ++i) {
                if (!self->tree->Flag((s32)i + offset)) {
                    self->candidates[count].point = node->Position(0) + i;
                    self->candidates[count].index = i + offset;
                    ++count;
                }
            }
        }
        cursor.Next();
    }
    if (count > self->tree->Root()->count) {
        count = self->tree->Root()->count;
    }
    if (count) {
        u32 choice = NextRandom() % count;
        u32 index = self->candidates[choice].index;
        const ObjectPosition* point = self->candidates[choice].point;
        f32 angle = RandomAngle();
        f32 radius = (s32)(NextRandom() % 10001 + 10000) / 10000.0f;
        Vec position = point->position;
        position.x += radius * Cos(angle);
        position.z += radius * Sin(angle);
        SpawnLeafParticle(self, index, position.x, position.z, 3.0f + position.y, position.y, point->id);
    }
}
}
