#include "game/Camera.h"
#include "game/Collision.h"
#include "game/CollisionEdge.h"
#include "game/Geometry.h"
#include "game/Texture.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/EraseManager.h"
#include "game/SaveGame.h"
typedef EraseManager EraseView;
#else
struct EraseView {
    u8 task[0x4C];
    // The center comes first, followed by the four corners in boundary order.
    Vec local[5];
    Vec world[5];
    f32 distance;
    bool checkTarget;
    Vec target;
    s32 actor;
    s32 mode;
    void* projection;
    TexturePalette* palette;
    GXTexObj textures[9];
    bool active;
    u8 field209;
    bool reset;
};

struct ActorLocations {
    u8 field00[0x29C78];
    Vec positions[65];
};
#endif

struct EraseFade {
    u32 field00;
    int level;
};

extern "C" {
#ifndef AWL_HOST
extern EraseView* gEraseManager;
extern ActorLocations* gSaveGame;
#endif
extern Vec lbl_802FC258;
extern Vec lbl_802FC264;
extern bool lbl_803493F0;

f32 GetCharacterEyeHeight(s32 actor);
MtxPtr GetCameraView(Camera*);
void UpdateEraseProjection(void*, const Mtx);
void PSMTXMultVecArray(const Mtx, const Vec*, Vec*, u32);

s32 UpdateEraseView(EraseView* self, u32) {
    if (self->mode == 2) {
        s32 actor = self->actor;
        Vec target;
        CopyVector(&target, &gSaveGame->positions[actor]);
        target.y += GetCharacterEyeHeight(actor);
        CopyVector(&self->target, &target);
    }
    MtxPtr view = GetCameraView(gCamera);
    if (self->active) {
        UpdateEraseProjection(self->projection, view);
        Mtx inverse;
        PSMTXInverse(view, inverse);
        PSMTXMultVecArray(inverse, self->local, self->world, 5);
        Vec direction;
        PSVECSubtract(&self->target, &self->world[0], &direction);
        self->distance = PSVECMag(&direction);
        if (0.0f != self->distance) {
            PSVECScale(&direction, &direction, 1.0f / self->distance);
        }
        self->reset = true;
        // A turn of up to 15 degrees still permits a gradual fade.
        if (lbl_803493F0 && !(PSVECDistance(&self->world[0], &lbl_802FC258) >= 1.0f) &&
            !(PSVECDotProduct(&direction, &lbl_802FC264) < 0.9659258f)) {
            self->reset = false;
        }
        lbl_803493F0 = true;
        CopyVector(&lbl_802FC258, &self->world[0]);
        CopyVector(&lbl_802FC264, &direction);
    }
    return 0;
}
}

enum Occlusion { Clear, TargetBlocked, ViewBlocked };

static inline bool BlocksView(EraseView* view, Vec* triangle) {
    if (!OverlapXZ(&view->world[1], 4, triangle, 3)) {
        return false;
    }
    u32 i, j;
    for (i = 0; i < 4; ++i) {
        Vec* a = &view->world[i + 1];
        Vec* b = &view->world[(i + 1) % 4 + 1];
        for (j = 0; j < 3; ++j) {
            if (CrossesAbove(a, b, &triangle[j], &triangle[(j + 1) % 3])) {
                return true;
            }
        }
    }
    for (u32 cornerIndex = 0; cornerIndex < 4; ++cornerIndex) {
        Vec* corner = &view->world[cornerIndex + 1];
        if (corner->y > TriangleHeight(triangle, corner)) {
            return true;
        }
    }
    return false;
}

static inline bool BlocksTarget(EraseView* view, Vec* triangle) {
    for (u32 i = 0; i < 3; ++i) {
        if (CrossesAbove(&view->world[0], &view->target, &triangle[i], &triangle[(i + 1) % 3])) {
            return true;
        }
    }
    return false;
}

static inline Occlusion CheckOcclusion(const Mtx matrix, CollisionRecord* record) {
    Occlusion result = Clear;
    u32 i;
    EraseView* view = gEraseManager;
    Vec center, delta;
    Vec local[3], triangle[3];
    PSMTXMultVec(matrix, &record->center, &center);
    PSVECSubtract(&center, &view->world[0], &delta);
    delta.y = 0.0f;
    if (PSVECMag(&delta) - record->radius >= view->distance) {
        return Clear;
    }
    for (i = 0; i < record->FaceCount(); ++i) {
        record->Triangle(i, local);
        PSMTXMultVecArray(matrix, local, triangle, 3);
        if (BlocksView(view, triangle)) {
            return ViewBlocked;
        }
        if (view->checkTarget && view->mode && BlocksTarget(view, triangle)) {
            result = TargetBlocked;
        }
    }
    return result;
}

static inline s32 Step(s32 delta) {
    if (delta < 0) {
        return -1;
    }
    return delta > 0;
}

static inline bool ApplyFade(EraseFade* self, Occlusion hit) {
    EraseView* view = gEraseManager;
    if (!view->active) {
        self->level = 0;
        return true;
    }
    s32 target;
    switch (hit) {
    case Clear:
        target = 0;
        break;
    case TargetBlocked:
        target = 4;
        break;
    case ViewBlocked:
        target = 8;
        break;
    }
    if (self->level == -1 || view->reset) {
        self->level = target;
        return true;
    }
    s32 level = self->level;
    self->level = level + Step(target - level);
    return true;
}

extern "C" bool UpdateOcclusionFade(EraseFade* self, const Mtx matrix, CollisionRecord* record) {
    Occlusion hit;
    if (!record) {
        hit = Clear;
    } else {
        hit = CheckOcclusion(matrix, record);
    }
    return ApplyFade(self, hit);
}
