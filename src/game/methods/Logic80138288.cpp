#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/Camera.h"
#include "game/FileManager.h"
#include "game/FrameEvents.h"
#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/Random.h"
#include "game/TaskCallbacks.inl"
#include "game/TevSetup.h"
#include "game/Texture.h"
#include "game/Wind.h"
#ifdef AWL_HOST
#include "game/Scene.h"
#endif

struct LeafVertex {
    Vec position;
    f32 s, t;
};

// Static data shares one base address with the four direction vectors.
static Vec directions[4] = {};
static const char* leafPaths[] = {"mapleaf-s0.oqt", "mapleaf-s1.oqt", "mapleaf-s2.oqt",
                                  "mapleaf-s3.oqt"};
static LeafVertex vertices[] = {{{-0.05f, 0, -0.05f}, 0, 0},
                                {{0.05f, 0, -0.05f}, 1, 0},
                                {{0.05f, 0, 0.05f}, 1, 1},
                                {{-0.05f, 0, 0.05f}, 0, 1}};
static Vec topNormal = {0, 1, 0};
static Vec bottomNormal = {0, -1, 0};
static char leafSource[] = "ObjectLeaf.cpp";
static char leafPalette[] = "mapleaf.tpl";

struct LeafFile {
    explicit LeafFile(const char* path) : buffer(NULL), ready(false), useBlock(false) {
        buffer = gFiles->Load(path);
    }

    ~LeafFile() {
        if (buffer) {
            gFiles->Release(buffer);
            buffer = NULL;
        }
    }

    void* buffer;
    bool ready;
    u8 decoded;
    bool useBlock;
    u8 field07;
};

struct LeafTree : ObjectTree {
    explicit LeafTree(void* source);
    virtual ~LeafTree();

    ObjectNode* Root() {
        return &data->root;
    }

    u8* flags;
};

struct LeafCandidate {
    const ObjectPosition* point;
    u32 index;
};

struct LeafParticle {
    Vec position;
    Vec display;
    Vec velocity;
    f32 floor;
    u32 texture;
    u32 frame;
    f32 rotation;
    u32 index;
};

struct LeafNode : ListNode<LeafParticle> {
    LeafNode();
    virtual ~LeafNode();

    LeafParticle particle;
};

struct LeafPool {
    LeafPool() : nodes(NULL) {}

    virtual ~LeafPool();

    void Init(u32 size) {
        count = size;
        nodes = new ("Env.h", 333) LeafNode[count];
        active.ClearLinks();
        free.ClearLinks();
        for (u32 i = 0; i < count; ++i) {
            free.Append(&nodes[i]);
        }
    }

    IntrusiveList<LeafParticle> active;
    IntrusiveList<LeafParticle> free;
    LeafNode* nodes;
    u32 count;
};

struct LeafEffect : Task {
    LeafEffect();
    virtual ~LeafEffect();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);

    LeafPool pool;
    LeafFile* file;
    LeafTree* tree;
    TexturePalette* palette;
    u32 spawnTimer;
    LeafCandidate* candidates;
};

struct LeafManager : Task {
    LeafManager();
    virtual ~LeafManager();
    virtual s32 BeginUpdate(u32 events);

    LeafEffect* effect;
};

LeafManager::LeafManager() {
    effect = new ("ObjectLeaf.cpp", 606) LeafEffect;
}

LeafManager::~LeafManager() {
    delete effect;
}

#ifdef AWL_HOST
// The original doesn't initialize this word. Dolphin shows three allocations:
// the title, a zeroed field on chapter entry, then the same slot reused across
// field loads. Preserve that slot's phase without reading uninitialized memory.
static u32 fieldSpawnTimer;
#endif

LeafEffect::LeafEffect() {
#ifdef AWL_HOST
    const bool title = gSceneController->currentScene == 42;
    spawnTimer = title ? 29 : 0;
    if (title) fieldSpawnTimer = 0;
    if (gSceneController->lastScene == 2) fieldSpawnTimer = 29;
#endif
    u32 season = gClock->Season();
    file = new (leafSource, 168) LeafFile(leafPaths[season]);
    tree = new (leafSource, 169) LeafTree(file->buffer);
    LoadTexturePalette(&palette, leafPalette);

    pool.Init(60);
    for (u32 i = 0; i < tree->Root()->count; ++i) {
        tree->flags[i] = 0;
    }
    candidates = new (leafSource, 185) LeafCandidate[tree->Root()->count];
}

#ifdef AWL_HOST
extern "C" u32* AwlLeafSpawnTimer(LeafEffect* effect) {
    if (gSceneController->currentScene == 4 && gSceneController->lastScene != 2)
        return &fieldSpawnTimer;
    return &effect->spawnTimer;
}
#endif

LeafNode::LeafNode() : ListNode<LeafParticle>(&particle) {}

LeafPool::~LeafPool() {
    active.ClearLinks();
    free.ClearLinks();
    if (nodes) {
        delete[] nodes;
        nodes = NULL;
    }
}

LeafEffect::~LeafEffect() {
    CloseTexturePalette(&palette);
    delete[] candidates;
    delete tree;
    delete file;
}

LeafTree::LeafTree(void* source) : ObjectTree(source) {
    flags = new ("QuadTree.h", 333) u8[data->root.count];
}

inline ObjectTree::~ObjectTree() {}

LeafTree::~LeafTree() {
    delete[] flags;
}

extern "C" {
f64 sin(f64);
f64 cos(f64);
MtxPtr GetCameraView(Camera*);
void ConfigureDisplayLightChannels(bool lit, bool vertexColors);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
}

typedef ListNode<LeafParticle> LeafLink;

static inline LeafLink* Acquire(LeafPool& pool) {
    if (pool.free.head.next == &pool.free.tail) {
        return NULL;
    }
    LeafLink* link = pool.free.tail.prev;
    link->Detach();
    pool.active.Append(link);
    return link;
}

static inline f32 RandomAngle() {
    return (s32)(NextRandom() % 62832) / 10000.0f;
}

static inline bool MoveLeaf(LeafLink* node) {
    bool expired = false;
    LeafParticle* leaf = node->value;
    f32 speed = GetInterpolatedWindSpeed(&gWind->speed);
    Vec wind;
    GetWindDirectionVector(&gWind->direction, &wind);
    PSVECScale(&wind, &wind, 0.05f * speed / 3.0f);
    leaf->position.x += wind.x;
    leaf->position.z += wind.z;
    leaf->position.y += leaf->velocity.y;
    f32 sway = (f32)sin(6.2831855f * leaf->frame / 60.0f);
    leaf->display.x = leaf->position.x + leaf->velocity.x * sway;
    leaf->display.z = leaf->position.z + leaf->velocity.z * sway;
    leaf->display.y = leaf->position.y;
    leaf->frame = (leaf->frame + 1) % 60;
    leaf->rotation = 60.0f * (3.1415927f * sway) / 180.0f;
    if (leaf->position.y <= leaf->floor) {
        expired = true;
    }
    return expired;
}

extern "C" void UpdateLeafParticles(LeafEffect* self) {
    LeafLink* end = &self->pool.active.tail;
    LeafLink* node = self->pool.active.head.next;
    while (node != end) {
        if (MoveLeaf(node)) {
            LeafLink* expired = node;
            node = node->next;
            self->tree->flags[expired->value->index] = 0;
            expired->Detach();
            self->pool.free.Append(expired);
        } else {
            node = node->next;
        }
    }
}

extern "C" void DrawLeafParticle(LeafEffect* self, LeafParticle* leaf) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    Mtx matrix;
    PSMTXRotRad(matrix, 'x', leaf->rotation);
    PSMTXTransApply(matrix, matrix, leaf->display.x, leaf->display.y, leaf->display.z);
    PSMTXConcat(GetCameraView(gCamera), matrix, matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXLoadNrmMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);

    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID map = setup.Texture();
    GXChannelID channel = setup.Color();
    ConfigureDisplayLightChannels(true, false);
    GXColor white = {255, 255, 255, 255};
    GXSetChanMatColor(channel, white);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXTexObj texture;
    self->palette->InitTexture(&texture, leaf->texture);
    GXLoadTexObj(&texture, map);
    GXSetTevOp(setup.Stage(), GX_MODULATE);
    setup.Append(coord, map, channel);
    setup.Apply();

    GXBegin(GX_QUADS, GX_VTXFMT0, 8);
    const LeafVertex* vertex;
    const Vec* normal = &topNormal;
    for (s32 i = 0; i < 4; ++i) {
        vertex = &vertices[i];
        GXPosition3f32(vertex->position.x, vertex->position.y, vertex->position.z);
        GXNormal3f32(normal->x, normal->y, normal->z);
        GXTexCoord2f32(vertex->s, vertex->t);
    }
    normal = &bottomNormal;
    for (s32 i = 3; i >= 0; --i) {
        vertex = &vertices[i];
        GXPosition3f32(vertex->position.x, vertex->position.y, vertex->position.z);
        GXNormal3f32(normal->x, normal->y, normal->z);
        GXTexCoord2f32(vertex->s, vertex->t);
    }
}

#ifdef AWL_HOST
extern "C" void DrawActiveLeafParticles(LeafEffect* self) {
    IntrusiveList<LeafParticle>& list = self->pool.active;
    for (LeafLink* node = list.head.next; node != &list.tail; node = node->next) {
        DrawLeafParticle(self, node->value);
    }
}
#endif

extern "C" void SpawnLeafParticle(LeafEffect* self, u32 index, f32 x, f32 z, f32 y, f32 floor,
                            u32 texture) {
    LeafLink* link = Acquire(self->pool);
    if (link) {
        LeafParticle* leaf = link->value;
        leaf->position.x = x;
        leaf->position.z = z;
        leaf->position.y = y;
        leaf->floor = floor;
        f32 angle = RandomAngle();
        leaf->velocity.x = 0.3f * (f32)cos(angle);
        leaf->velocity.z = 0.3f * (f32)sin(angle);
        leaf->velocity.y = -0.02f;
        leaf->frame = 0;
        leaf->rotation = 0.0f;
        leaf->texture = texture;
        leaf->index = index;
        self->tree->flags[index] = 1;
    }
}

LeafNode::~LeafNode() {}
