#include "game/Camera.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FileBuffer.h"
#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/TaskCallbacks.inl"
#include "game/Wind.h"
#ifdef AWL_HOST
#include "sdk/particles.h"
#endif

static Vec particleNorth = axisNorth;
static Vec particleSouth = axisSouth;
static Vec particleWest = axisWest;
static Vec particleEast = axisEast;

inline ObjectTree::~ObjectTree() {}

struct VisibilityObject {
    VisibilityObject();
    ~VisibilityObject();

    Vec center;
    f32 radius, height;
    u32 cells[4];
    u32 count;
    f32 distance;
};

struct ParticleTree : ObjectTree {
    explicit ParticleTree(void* source);
    virtual ~ParticleTree();
    VisibilityObject* objects;

    VisibilityObject* At(u32 index) {
        return objects + index;
    }
};

struct ParticleDefinition {
    u32 id;
    u32 settings;
};

struct ParticleFile : FileBuffer {
    explicit ParticleFile(const char* path) {
        Load(path);
    }
};

struct ParticleTableData {
    u32 count;
    const ParticleDefinition* definitions;
    u8* groups;
    u32 size;
    u32* lookup;
};

struct ParticleTable : ParticleTableData {
    virtual ~ParticleTable();

    ParticleTable(const ParticleDefinition* table, u32 length) {
        u32 i;
        definitions = table;
        count = length;
        size = 0;
        for (i = 0; i < count; ++i) {
            if (definitions[i].id > size) {
                size = definitions[i].id;
            }
        }
        ++size;
        lookup = new ("MapObject.h", 230) u32[size];
        for (u32 id = 0; id < size; ++id) {
            for (i = 0; i < count; ++i) {
                if (id == definitions[i].id) {
                    break;
                }
            }
            if (i >= count) {
                lookup[id] = -1;
            } else {
                lookup[id] = i;
            }
        }
        groups = new ("MapObject.h", 249) u8[count];
    }

    u32 Index(u32 id) const {
        if (id >= size) {
            return -1;
        }
        return lookup[id];
    }

    const u32* Settings(u32 id) const {
        u32 index = Index(id);
        if (index == -1) {
            return NULL;
        }
        return &definitions[index].settings;
    }
};

struct ParticleCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    ParticleCursor() : depth(-1) {}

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

    u32 Offset() const {
        return offset;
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

struct MapParticle : Task {
    MapParticle();
    virtual ~MapParticle();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);

    s32 bank;
    ParticleTree* tree;
    u32 mask;
};

extern "C" {
static const ParticleDefinition particleDefinitions[] = {
    {0, 159}, {1, 160}, {2, 161}, {3, 162}, {4, 163}, {5, 210},
};

ParticleFile* mapParticleFile;
ParticleTable* mapParticleTable;
GplResource* lbl_80349080;
u32 lbl_80349088;

extern void* gParticleManager;
s32 LoadParticleBank(void*, const char*);
void UpdateParticleSystem(void*, u32);
void ReleaseMapParticles(MapParticle*);
void InitializeMapParticleEffects(MapParticle*);
void StartMapParticleEmitters(MapParticle*, ParticleTree*);
void StartMapParticleAtPoint(MapParticle*, ObjectPoint*, VisibilityObject*);
void UpdateMapParticleWind(MapParticle*);
}

MapParticle::MapParticle() {}

MapParticle::~MapParticle() {
    ReleaseMapParticles(this);
}

#ifdef AWL_HOST
extern "C" void psKillAllParticles();
extern "C" void psKillAllGenerators();
void ReleaseMapParticles(MapParticle* self) {
    psKillAllParticles();
    psKillAllGenerators();
    AwlClearParticleBank(self->bank);
    delete mapParticleTable;
    mapParticleTable = NULL;
    delete self->tree;
    self->tree = NULL;
    delete mapParticleFile;
    mapParticleFile = NULL;
}
#endif

extern "C" void LoadMapParticles(MapParticle* self, const char* path, GplResource* resource) {
    lbl_80349080 = resource;
    mapParticleTable = new ("MapParticle.cpp", 117) ParticleTable(particleDefinitions, 6);
    self->bank = LoadParticleBank(gParticleManager, "map");
    mapParticleFile = new ("MapParticle.cpp", 120) ParticleFile(path);
    self->tree = new ("MapParticle.cpp", 121) ParticleTree(mapParticleFile->buffer);
    InitializeMapParticleEffects(self);
}

void InitializeMapParticleEffects(MapParticle* self) {
    UpdateWindEffects(Wind::Manager::Instance());
    lbl_80349088 = 0;
    StartMapParticleEmitters(self, self->tree);
    UpdateMapParticleWind(self);
    for (u32 i = 0; i < 90; ++i) {
        UpdateParticleSystem(gParticleManager, 0);
    }
}

void StartMapParticleEmitters(MapParticle* self, ParticleTree* tree) {
    ParticleCursor cursor;
    for (cursor.Begin(&tree->data->root); cursor.depth >= 0; cursor.Next()) {
        ObjectNode* node = cursor.Current();
        if (cursor.stack[cursor.depth].node->Leaf()) {
            u32 offset = cursor.Offset();
            for (u32 i = 0; i < node->count; ++i) {
                StartMapParticleAtPoint(self, &node->points[i], tree->At(i + offset));
            }
        }
    }
}

ParticleTree::ParticleTree(void* source) : ObjectTree(source) {
    objects = new ("QuadTree.h", 333) VisibilityObject[data->root.count];
}

ParticleTree::~ParticleTree() {
    delete[] objects;
}

ParticleTable::~ParticleTable() {
    delete[] lookup;
    delete[] groups;
}

struct ParticleBounds {
    Vec center;
    f32 radius, height, radiusXZ;

    ParticleBounds() {}

    void Set(f32, f32, f32, f32, f32, f32);
    void Transform(const Mtx transform);
};

struct ParticleExtents {
    Vec min, max;
};

#ifndef AWL_HOST
struct ParticleGenerator {
    u8 reserved[0x24];
    Vec position;
    Vec velocity;
};
#endif

struct ParticleHandle {
    ParticleGenerator* generator;
    bool infinite;

    union {
        Vec initialVelocity;
    };
};

struct WindParticle {
    WindParticle();
    ~WindParticle();
    ParticleHandle handle;
    s32 frame;
};

static WindParticle particles[2];

extern "C" {
ParticleHandle StartBankParticleGenerator(void*, s32, s32, s32, bool);
void SetParticleHandlePosition(ParticleHandle*, f32, f32, f32);
void InitVisibilityObject(VisibilityObject*, const ParticleBounds*);
double sin(double);
Vec* GetCameraPosition(Camera*);
#ifdef AWL_HOST
void ConfigureParticleCamera(void*, const Vec*, const Vec*, const Vec*);
#else
void ConfigureParticleCamera(void*, const Vec*, const Vec*, s32);
#endif
bool IsVisibilityObjectVisible(VisibilityObject*);
}

static inline ParticleBounds* ModelBounds(u32 id) {
    static ParticleBounds bounds;
    const u32* index = mapParticleTable->Settings(id);
    if (!index) {
        return 0;
    }
    const ParticleExtents& limits = Field<ParticleExtents>(lbl_80349080->Aux(*index), 0);
    bounds.Set(limits.min.x, limits.min.y, limits.min.z, limits.max.x, limits.max.y, limits.max.z);
    return &bounds;
}

void StartMapParticleAtPoint(MapParticle*, ObjectPoint* point, VisibilityObject* object) {
    if (point->id >= 10000) {
        s32 index = point->id - 10000;
        ParticleHandle handle;
        handle = StartBankParticleGenerator(gParticleManager, index + 1, 1, index, false);
        SetParticleHandlePosition(&handle, point->transform[0][3], point->transform[1][3],
                    point->transform[2][3]);
        ParticleBounds* bounds = ModelBounds(index);
        if (bounds) {
            bounds->Transform(point->transform);
            InitVisibilityObject(object, bounds);
        }
        if (index == 2 && lbl_80349088 < 2) {
            WindParticle& particle = particles[lbl_80349088++];
            particle.frame = 0;
            particle.handle = handle;
        }
    }
}

void UpdateMapParticleWind(MapParticle*) {
    for (u32 i = 0; i < lbl_80349088; ++i) {
        WindParticle& particle = particles[i];
        particle.frame = (particle.frame + 1) % 45;
        f32 phase = sin(6.283185307f * particle.frame / 45.0f);
        f32 speed = GetInterpolatedWindSpeed(&Wind::Manager::Instance()->speed);
        Vec wind;
        GetWindDirectionVector(&Wind::Manager::Instance()->direction, &wind);
        PSVECScale(&wind, &wind, (0.01f * speed / 3.0f) * (1.0f + 0.2f * phase));
        wind.y = 0.02f;
        particle.handle.generator->velocity.x = wind.x;
        particle.handle.generator->velocity.y = wind.y;
        particle.handle.generator->velocity.z = wind.z;
    }
}

static inline u32 VisibilityMask(const ObjectPoint* point, VisibilityObject* object) {
    if (point->id >= 10000) {
        s32 index = point->id - 10000 + 1;
        if (!IsVisibilityObjectVisible(object)) {
            return 0;
        }
        return 1u << index;
    }
    return 0;
}

static inline u32 CalculateMask(ParticleTree* tree) {
    u32 mask = 0;
    ParticleCursor cursor;
    for (cursor.Begin(&tree->data->root); cursor.depth >= 0; cursor.Next()) {
        ObjectNode* node = cursor.Current();
        if (cursor.stack[cursor.depth].node->Leaf()) {
            u32 i, offset;
            offset = cursor.offset;
            for (i = 0; i < node->count; ++i) {
                mask |= VisibilityMask(node->Point(i), tree->At(i + offset));
            }
        }
    }
    return mask;
}

extern "C" s32 LateUpdateMapParticles(MapParticle* self) {
    void* manager = gParticleManager;
    Vec position = *GetCameraPosition(gCamera);
    Vec target = *gCamera->Direction();
    PSVECAdd(&position, &target, &target);
    ConfigureParticleCamera(manager, &position, &target, 0);

    u32 mask = CalculateMask(self->tree);
    self->mask = mask;
    self->mask |= 1;
    self->mask = (~self->mask << 16) | self->mask;
    UpdateParticleSystem(manager, self->mask);
    gTasks->DrawQueue::Register(self, 0x9001);
    return 0;
}
