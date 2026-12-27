#include "game/ResourceArchive.h"
#include "game/Directions.h"
#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/Screen.h"
#include "game/Task.h"
#include "game/Texture.h"
#include "game/VectorMath.h"
#include "game/FileBuffer.h"

struct EffectArchive;
extern EffectArchive* gPathDataArchive;

struct EffectArchive : Singleton<EffectArchive, &gPathDataArchive> {
    ResourceArchive archive;
    EffectArchive();
};

EffectArchive::EffectArchive() : Singleton<EffectArchive, &gPathDataArchive>(this) {}

#ifdef AWL_HOST
#include "game/EraseManager.h"
#else
struct Class_80299338 {
    virtual ~Class_80299338() {}
};

struct Class_802DFC00 : Class_80299338 {
    virtual ~Class_802DFC00();
};

struct EraseManager;
extern EraseManager* gEraseManager;
#endif
extern Vec lbl_802FC258;
extern Vec lbl_802FC264;
bool lbl_803493F0;

#ifndef AWL_HOST
struct EraseManager : Task, Singleton<EraseManager, &gEraseManager> {
    EraseManager();
    virtual ~EraseManager();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);

    Vec center;
    Vec corners[4];
    u8 field88[0x58];
    Class_802DFC00* projection;
    TexturePalette* palette;
    GXTexObj textures[9];
    bool active;
    u8 field209;
    bool enabled;
};
#endif

extern "C" {
void SetEraseTargetCheck(EraseManager*, bool);
void SetEraseTargetActor(EraseManager*, u32);
void ReleaseEraseManager(EraseManager*);
void InitializeEraseProjection(Class_802DFC00*, u32, u32, f32, f32);
double tan(double);
}

EraseManager::EraseManager() : Singleton<EraseManager, &gEraseManager>(this) {
    active = false;
    lbl_803493F0 = false;
    CopyVector(&lbl_802FC258, &origin);
    CopyVector(&lbl_802FC264, &origin);
#ifdef AWL_HOST
    reset = true;
#else
    enabled = true;
#endif
    SetEraseTargetCheck(this, true);
    SetEraseTargetActor(this, 0);
}

EraseManager::~EraseManager() {
    ReleaseEraseManager(this);
}

static inline void SetPoint(Vec& point, f32 x, f32 y, f32 z) {
    point.x = x;
    point.y = y;
    point.z = z;
}

extern "C" void InitializeEraseManager(EraseManager* self, f32 fov, f32 aspect, f32 depth) {
    if (self->active) {
        return;
    }
    self->active = true;
    self->projection = new ("EraseManager.cpp", 84) Class_802DFC00;
    InitializeEraseProjection(self->projection, gScreen->mode->fbWidth, gScreen->mode->efbHeight, fov, aspect);
    LoadTexturePalette(&self->palette, "alphapat.tpl");
    for (u32 i = 0; i < 9; ++i) {
        InitTexture(&self->textures[i], self->palette->Entry(i), GX_REPEAT, GX_NEAR);
    }

    f32 height = depth * (f32)tan(0.017453292f * (fov / 2.0f));
    f32 width = height * aspect;
#ifdef AWL_HOST
    SetPoint(self->local[0], 0.0f, 0.0f, 0.0f);
    SetPoint(self->local[1], -width, height, -depth);
    SetPoint(self->local[2], width, height, -depth);
    SetPoint(self->local[3], width, -height, -depth);
    SetPoint(self->local[4], -width, -height, -depth);
#else
    SetPoint(self->center, 0.0f, 0.0f, 0.0f);
    SetPoint(self->corners[0], -width, height, -depth);
    SetPoint(self->corners[1], width, height, -depth);
    SetPoint(self->corners[2], width, -height, -depth);
    SetPoint(self->corners[3], -width, -height, -depth);
#endif
    gTasks->Register(self, 0x101);
}

static FileBuffer firstBuffer;
static FileBuffer secondBuffer;

#ifdef AWL_HOST
#include "sdk/boot.h"
extern "C" void AwlCreateEraseManager(const char* source, int line) {
    new (source, line) EraseManager;
}
#endif
