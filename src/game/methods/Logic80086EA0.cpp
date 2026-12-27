#include "game/CameraPreset.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/FieldView.h"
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

extern "C" {
extern OrbitView* gFieldView;
void ApplyOrbitCameraSettings(OrbitView*, const CameraPreset*);
void UpdateOrbitCameraView(OrbitView*);
}

#endif

static const f32 RADIANS = 0.017453292f;

struct PanView;
extern PanView* gPanView;

struct PanView : OrbitView, Task, Singleton<PanView, &gPanView> {
    PanView();
    virtual ~PanView();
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
    Vec offset;
};

extern CameraPreset panViewPreset;

static inline Vec ZeroOffset() {
    Vec offset = {0.0f, 0.0f, 0.0f};
    return offset;
}

PanView::PanView() : Singleton<PanView, &gPanView>(this), mode(0), offset(ZeroOffset()) {
    ApplyOrbitCameraSettings(this, &panViewPreset);
}

PanView::~PanView() {}

#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/modules.h"

extern "C" Task* AwlCreatePanView(const char* source, int line) {
    return new (source, line) PanView;
}
#endif

extern "C" void UpdatePanCameraView(PanView* camera) {
    OrbitView* field = gFieldView;
    switch (camera->mode) {
    case 0: {
        camera->offset.y += 0.12f;
        if (camera->offset.y >= 360.0f) {
            camera->offset.y -= 360.0f;
        }
        ApplyOrbitCameraSettings(camera, &panViewPreset);
        ApplyOrbitCameraSettings(field, &panViewPreset);
        Vec rotation = {0.0f, 0.0f, 0.0f};
        rotation.x = panViewPreset.rotation.x + RADIANS * camera->offset.x;
        rotation.y = panViewPreset.rotation.y + RADIANS * camera->offset.y;
        rotation.z = panViewPreset.rotation.z + RADIANS * camera->offset.z;
        camera->settings.rotation = rotation;
        field->settings.rotation = rotation;
        break;
    }
    }
    UpdateOrbitCameraView(camera);
    UpdateOrbitCameraView(field);
}
