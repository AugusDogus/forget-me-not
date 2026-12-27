#include "game/CameraPreset.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/FishingSession.h"
#include "game/SaveGame.h"
#include <new>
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
#endif

extern "C" {
#ifdef AWL_HOST
void ApplyFieldCameraPreset(FieldView*);
void RefreshFieldCameraPlane(FieldView*);
#else
extern ActorPositions* gSaveGame;
extern OrbitView* gFieldView;
void ApplyOrbitCameraSettings(OrbitView*, const CameraPreset*);
void UpdateOrbitCameraView(OrbitView*);
void ApplyFieldCameraPreset(OrbitView*);
void RefreshFieldCameraPlane(OrbitView*);
#endif
}

static const f32 RADIANS = 0.017453292f;

struct RoomView;
extern RoomView* gRoomView;

struct RoomView : OrbitView, Task, Singleton<RoomView, &gRoomView> {
    RoomView();
    virtual ~RoomView();
    s32 BeginUpdate(u32 events);

    s32 Tick(u32 events) {
        return 0;
    }

    s32 EndUpdate(u32 events) {
        return 0;
    }

    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);

    Vec offset;
};

extern CameraPreset roomViewPreset;
extern "C" void ApplyRoomPresetToFieldCamera(RoomView*);

#ifdef AWL_HOST
Task* AwlCreateFishingView() {
    static u8 roomView[sizeof(RoomView)] __attribute__((aligned(__alignof__(RoomView))));
    return new (roomView) RoomView;
}

extern "C" const OrbitView* GetEventFishingActor(const FishingData* data) {
    return static_cast<const RoomView*>(data->actor);
}
#endif

static inline Vec ZeroOffset() {
    Vec offset = {0.0f, 0.0f, 0.0f};
    return offset;
}

RoomView::RoomView() : Singleton<RoomView, &gRoomView>(this), offset(ZeroOffset()) {
    ApplyOrbitCameraSettings(this, &roomViewPreset);
    ApplyRoomPresetToFieldCamera(this);
}

RoomView::~RoomView() {
    if (gSaveGame->rooms[0] == 1) {
        ApplyFieldCameraPreset(gFieldView);
        gFieldView->settings.position = gSaveGame->positions[0];
        RefreshFieldCameraPlane(gFieldView);
    }
}

extern "C" void UpdateRoomCameraView(RoomView* camera) {
    ApplyOrbitCameraSettings(camera, &roomViewPreset);
    camera->settings.distance = 18.0f;
    Vec rotation = {0.0f, 0.0f, 0.0f};
    rotation.x = roomViewPreset.rotation.x + RADIANS * camera->offset.x;
    rotation.y = roomViewPreset.rotation.y + RADIANS * camera->offset.y;
    rotation.z = roomViewPreset.rotation.z + RADIANS * camera->offset.z;
    camera->settings.rotation = rotation;
    UpdateOrbitCameraView(camera);
}
