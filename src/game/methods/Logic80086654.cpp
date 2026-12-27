#include "game/CameraPreset.h"
#include "game/TaskCallbacks.inl"
#include "game/Directions.h"
#include "game/MapWorld.h"
#include "game/TextureBlocks.h"

// The camera vector initializers share a pool with the texture blocks.
static const Vec defaultFocus = {0.0f, 0.0f, 0.0f};
static const Vec defaultRotation = {0.0f, 0.0f, 0.0f};

#ifdef AWL_HOST
#include "game/FishingManager.h"
#include "game/SaveGame.h"
extern "C" {
#else
struct OrbitView {
    OrbitView();
    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Vec position;
    Vec orbitRotation;
    bool enabled;
    bool limited;
    Vec minimum;
    Vec maximum;

    void SetYaw(f32 yaw) {
        if (enabled) {
            settings.rotation.y = yaw;
        }
    }
};

struct ActorPositions {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};

struct TrackedActor {
    u8 field00[0x54];
    Vec position;
};

extern "C" {
extern TrackedActor* gFishingManager;
extern ActorPositions* gSaveGame;
void ApplyOrbitCameraSettings(OrbitView*, const CameraPreset*);
void UpdateOrbitCameraView(OrbitView*);
#endif

Vec* GetOrbitCameraPosition(OrbitView*);
f64 atan2(f64, f64);
}

static const f32 RADIANS = 0.017453292f;

#ifndef AWL_HOST
struct FocusView;
extern FocusView* gFocusView;

struct FocusView : OrbitView, Task, Singleton<FocusView, &gFocusView> {
    FocusView();
    virtual ~FocusView();
    s32 BeginUpdate(u32 events);

    s32 Tick(u32 events) {
        return 0;
    }

    s32 EndUpdate(u32 events) {
        return 0;
    }

    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);

    s32 mode;
    Vec target;
    Vec rotation;
    Vec offset;
    Vec direction;
};
#endif

static const Vec north = axisNorth;
static const Vec south = axisSouth;
static const Vec west = axisWest;
static const Vec east = axisEast;

extern const CameraPreset lbl_802ABC18;

// Separate initializers keep one constant-pool entry per vector.
static inline Vec ZeroTarget() {
    Vec t = {0.0f, 0.0f, 0.0f};
    return t;
}

static inline Vec ZeroRotation() {
    Vec t = {0.0f, 0.0f, 0.0f};
    return t;
}

static inline Vec ZeroOffset() {
    Vec t = {0.0f, 0.0f, 0.0f};
    return t;
}

static inline Vec ZeroDirection() {
    Vec t = {0.0f, 0.0f, 0.0f};
    return t;
}

FocusView::FocusView()
    : Singleton<FocusView, &gFocusView>(this), mode(0), target(ZeroTarget()),
      rotation(ZeroRotation()), offset(ZeroOffset()), direction(ZeroDirection()) {
    ApplyOrbitCameraSettings(this, &lbl_802ABC18);
}

FocusView::~FocusView() {}

extern "C" void UpdateFocusCameraView(FocusView* camera) {
    Vec direction;
    Vec position;
    switch (camera->mode) {
    case 0: {
#ifdef AWL_HOST
        camera->target = gFishingManager->cast.position;
#else
        camera->target = gFishingManager->position;
#endif
        camera->settings.position = camera->target;
        camera->settings.distance = 18.0f;
        position = gSaveGame->positions[0];
#ifdef AWL_HOST
        direction = gFishingManager->cast.position;
#else
        direction = gFishingManager->position;
#endif
        direction.x -= position.x;
        direction.y -= position.y;
        direction.z -= position.z;
        PSVECNormalize(&direction, &direction);
        Vec angle = {0.0f, 0.0f, 0.0f};
        angle.x = -0.436332315f + RADIANS * camera->offset.x;
        f32 yaw = f32(atan2(direction.x, direction.z));
        f32 yawOffset = RADIANS * camera->offset.y;
        angle.y = yawOffset + (3.14159265f + yaw);
        angle.z = RADIANS * camera->offset.z;
        camera->rotation = angle;
        camera->settings.rotation = camera->rotation;
        break;
    }
    case 1:
        camera->settings.position = camera->target;
        camera->settings.rotation = camera->rotation;
        break;
    case 2: {
        position = gSaveGame->positions[0];
        position.y -= 1.0f;
        camera->settings.position = position;
        camera->settings.distance = 5.0f;
        Vec angle = {0.0f, 0.0f, 0.0f};
        angle.y = f32(atan2(camera->direction.x, camera->direction.z));
        camera->settings.rotation = angle;
        break;
    }
    }
    UpdateOrbitCameraView(camera);
    position = *GetOrbitCameraPosition(camera);
    f32 height = gMapWorld->CameraHeight(&position);
    f32 depth = height - position.y;
    if (depth > 0.0f) {
        f32 factor = depth;
        factor *= 0.25f;
        if (factor > 1.0f) {
            factor = 1.0f;
        }
        f32 pitch = -f32(atan2(height - (camera->settings.position.y + camera->settings.target.y),
                               camera->settings.distance));
        Vec angle = {pitch * factor, 0.0f, 0.0f};
        camera->orbitRotation = angle;
        UpdateOrbitCameraView(camera);
        camera->orbitRotation = origin;
    }
}
