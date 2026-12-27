#include "dolphin/types.h"
#include "game/TaskCallbacks.inl"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/FileManager.h"
#include "game/Geometry.h"
#include "game/Memory.h"

extern "C" bool MatchesYoungCattleLocation(void*, s32 kind) {
    return kind == 2 || kind == 3 || kind == 8 || kind == 9 || kind == 14 || kind == 15 ||
           kind == 20 || kind == 21;
}

extern "C" bool MatchesCalfLocation(void*, s32 kind) {
    return kind == 4 || kind == 5 || kind == 10 || kind == 11 || kind == 16 || kind == 17 ||
           kind == 22 || kind == 23;
}

struct VariantTable {
    u8 header[8];

    union Entry {
        struct {
            u8 active : 1;
        } flags;

        u8 variants[4];
    } entries[];
};

extern "C" s32 GetModelVariantId(VariantTable* self, s32 id, s32 variation) {
    if (!self->entries[id].flags.active)
        return id;
    return !variation ? id : self->entries[id].variants[variation];
}

struct TerrainGeometry {
    Vec minimum;
    Vec maximum;
    u8 column;
    u8 row;
    u8 layer;
};

struct TerrainPart : Task {
    u8 column;
    u8 layer;
    Vec position;
    GplInstance* instance;
    GplResource* resource;
    u8 bounds[sizeof(Bounds)];
    u32 field7C;

    TerrainPart(const char* path) : instance(NULL), resource(NULL) {
        LoadGpl(&resource, path);
        CreateDisplayObject(&instance, resource, 0, NULL);
        const TerrainGeometry& geometry = Field<TerrainGeometry>(resource->Aux(), 0);
        Field<Bounds>(bounds, 0).Set(geometry.minimum.x, geometry.minimum.y, geometry.minimum.z,
                                     geometry.maximum.x, geometry.maximum.y, geometry.maximum.z);
        position.x = 0.0f;
        position.y = 0.0f;
        position.z = 0.0f;
        column = geometry.column;
        layer = geometry.layer;
    }

    virtual ~TerrainPart();
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 Draw(u32);
};

TerrainPart::~TerrainPart() {
    ReleaseDisplayObject(&instance);
    CloseGpl(&resource);
}

struct PaletteListener {
    void* links[4];
    PaletteListener();
    virtual ~PaletteListener();
    virtual void Bind() = 0;
    virtual void Unbind() = 0;
};

struct TerrainManager : Task, PaletteListener {
    TerrainPart** parts;
    u32 field64;
    TerrainPart* reservoir;
    TerrainPart* bottom;
    TexturePalette* palette;

    TerrainManager();
    virtual ~TerrainManager();
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Tick(u32);
    virtual void Bind();
    virtual void Unbind();
    virtual s32 Draw(u32);
};

static const char* terrainParts[32] = {
    "jimen-L-0-0-0.gpl", "jimen-L-1-0-0.gpl", "jimen-L-2-0-0.gpl", "jimen-L-3-0-0.gpl",
    "jimen-L-0-0-1.gpl", "jimen-L-1-0-1.gpl", "jimen-L-2-0-1.gpl", "jimen-L-3-0-1.gpl",
    "jimen-L-0-0-2.gpl", "jimen-L-1-0-2.gpl", "jimen-L-2-0-2.gpl", "jimen-L-3-0-2.gpl",
    "jimen-L-0-0-3.gpl", "jimen-L-1-0-3.gpl", "jimen-L-2-0-3.gpl", "jimen-L-3-0-3.gpl",
};

// Both lists are stored. This loader switches only the reservoir path.
static const char* alternateParts[32] = {
    "jimen1-L-0-0-0.gpl", "jimen1-L-1-0-0.gpl", "jimen1-L-2-0-0.gpl", "jimen1-L-3-0-0.gpl",
    "jimen1-L-0-0-1.gpl", "jimen1-L-1-0-1.gpl", "jimen1-L-2-0-1.gpl", "jimen1-L-3-0-1.gpl",
    "jimen1-L-0-0-2.gpl", "jimen1-L-1-0-2.gpl", "jimen1-L-2-0-2.gpl", "jimen1-L-3-0-2.gpl",
    "jimen1-L-0-0-3.gpl", "jimen1-L-1-0-3.gpl", "jimen1-L-2-0-3.gpl", "jimen1-L-3-0-3.gpl",
};

extern "C" {
struct TerrainSave;
extern TerrainSave* gSaveGame;
TexturePalette* GetMapGroundPalette();
void LoadTerrainParts(TerrainManager*, u8);
void ReleaseTerrainParts(TerrainManager*);
}

struct TerrainSave : Singleton<TerrainSave, &gSaveGame> {
    u8 data[0x299A4];
    u8 alternate;

    u8 Alternate() const {
        return alternate;
    }
};

TerrainManager::TerrainManager() : parts(NULL), palette(NULL) {
    LoadTerrainParts(this, TerrainSave::Instance()->Alternate());
}

TerrainManager::~TerrainManager() {
    ReleaseTerrainParts(this);
}

extern "C" void LoadTerrainParts(TerrainManager* self, u8 alternate) {
    TaskManager* tasks = TaskManager::Instance();
    const char** names = terrainParts;
    self->parts = new ("ObjectGround.cpp", 196) TerrainPart*[32];
    for (u32 i = 0; i < 32; ++i)
        self->parts[i] = NULL;
    for (u32 i = 0; i < 32 && names[i]; ++i) {
        self->parts[i] = new ("ObjectGround.cpp", 203) TerrainPart(names[i]);
        tasks->Register(self->parts[i], 0xA000 + i);
    }
    if (!alternate)
        self->reservoir = new ("ObjectGround.cpp", 223) TerrainPart("jimen-reservoir-0.gpl");
    else
        self->reservoir = new ("ObjectGround.cpp", 227) TerrainPart("jimen-reservoir-1.gpl");
    tasks->Register(self->reservoir, 0xA001);
    if (gFiles->Exists("jimen-bottom.gpl")) {
        self->bottom = new ("ObjectGround.cpp", 234) TerrainPart("jimen-bottom.gpl");
        tasks->Register(self->bottom, 0xA001);
    } else {
        self->bottom = NULL;
    }
    self->Bind();
}

extern "C" void ReleaseTerrainParts(TerrainManager* self) {
    for (u32 i = 0; i < 32; ++i) {
        delete self->parts[i];
        self->parts[i] = NULL;
    }
    operator delete(self->parts);
    if (self->reservoir) {
        delete self->reservoir;
        self->reservoir = NULL;
    }
    if (self->bottom) {
        delete self->bottom;
        self->bottom = NULL;
    }
    self->Unbind();
}

void TerrainManager::Bind() {
    palette = GetMapGroundPalette();
    for (u32 i = 0; i < 32 && parts[i]; ++i)
        parts[i]->resource->Bind(palette);
    reservoir->resource->Bind(palette);
    if (bottom)
        bottom->resource->Bind(palette);
}
