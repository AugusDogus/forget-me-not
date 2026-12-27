#include "game/CameraPreset.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/TaskCallbacks.inl"
#include "game/states/GuideStates.h"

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

struct ViewSnapshot {
    Vec position;
    Vec target;
    Vec rotation;
    Vec orbit;
    f32 distance;

    Vec Rotation(f32 yaw) const {
        Vec value = {rotation.x, yaw, rotation.z};
        return value;
    }
};

struct FieldView;
extern FieldView* gFieldView;

struct FieldView : OrbitView, Task, Singleton<FieldView, &gFieldView> {
    FieldView();
    virtual ~FieldView();
    s32 BeginUpdate(u32 events);

    s32 Tick(u32 events) {
        return 0;
    }

    s32 EndUpdate(u32 events) {
        return 0;
    }

    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);

    s32 state;
    u32 yawTimer;
    f32 targetYaw;
    f32 startYaw;
    u8 data114[8];
    Vec from;
    Vec to;
    s32 timer;
    s32 duration;
    ViewSnapshot snapshot;
    bool saved;
    Vec normal;
    f32 pointPlane;
    f32 cameraPlane;
    bool inFront;
};

CameraPreset guideCamera = {
    {0.0f, 0.0f, 0.0f},
    {0.0f, 1.5f, 0.0f},
    {-0.14835298f, 4.712389f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    12.0f, 1.3333334f, 30.2f, 0.3f, 1024.0f,
};

typedef GuideStates Owner;

StateEntry<GuideStates, 3> guideStatesTable[] = {
    {&Owner::fn_80085C5C, {&Owner::fn_80085C68, &Owner::fn_80085C74}},
    {&Owner::fn_80085C60, {&Owner::fn_80085C6C, &Owner::UpdateFieldCameraYawTransition}},
    {&Owner::fn_80085C64, {&Owner::fn_80085C70, &Owner::fn_80085D14}},
};

extern "C" {
extern StateEntry<FieldView, 3, s32 (FieldView::*)(), s32 (FieldView::*)()> lbl_802AB9F0[];
extern u8 padCopyStatus[];
void ApplyOrbitCameraSettings(OrbitView*, const CameraPreset*);
void UpdateOrbitCameraView(OrbitView*);
Vec* GetOrbitCameraPosition(OrbitView*);
void SetOrbitCameraEye(OrbitView*, const Vec*);
s32 EnterFieldCameraState(FieldView*, s32);
f64 atan2(f64, f64);
}

FieldView::FieldView() : Singleton<FieldView, &gFieldView>(this), state(0), saved(false) {
    ApplyOrbitCameraSettings(this, &guideCamera);
    EnterFieldCameraState(this, 0);
}

extern "C" s32 BeginFieldCameraUpdate(FieldView* camera) {
    (camera->*lbl_802AB9F0[camera->state].handlers[1])();
    gTasks->UpdateQueue::Register(camera, 1);
    gTasks->DrawQueue::Register(camera, 1);
    return 0;
}

static inline f32 PlaneDot(const Vec& normal, const Vec& point) {
    return normal.z * point.z + (normal.x * point.x + normal.y * point.y);
}

static inline void RefreshPlane(FieldView* camera) {
    Vec normal = unitZ;
    UpdateOrbitCameraView(camera);
    Vec position;
    position = *GetOrbitCameraPosition(camera);
    Mtx rotation;
    PSMTXRotRad(rotation, 'y', camera->settings.rotation.y);
    PSMTXMultVec(rotation, &normal, &normal);
    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
    camera->normal = normal;
    camera->cameraPlane = -PlaneDot(camera->normal, position);
}

extern "C" {
void RefreshFieldCameraPlane(FieldView* camera) {
    RefreshPlane(camera);
}

void AdjustFieldCameraForTerrain(FieldView* camera) {
    Vec point;
    point = *GetOrbitCameraPosition(camera);
    f32 height = gMapWorld->CameraHeight(&point);
    f32 delta = (height + camera->settings.target.y) -
                (camera->settings.position.y + camera->settings.target.y);
    f32 pitch = -static_cast<f32>(atan2(delta, camera->settings.distance));
    Vec orbit = {pitch, 0.0f, 0.0f};
    camera->orbitRotation = orbit;
    RefreshPlane(camera);
    camera->orbitRotation = origin;
    point = *GetOrbitCameraPosition(camera);
    height = gMapWorld->CameraHeight(&point);
    if (point.y < height) {
        point.y = height;
        SetOrbitCameraEye(camera, &point);
    }
}

void UpdateFieldCameraPointPlane(FieldView* camera, const Vec* point) {
    Vec position;
    position = *GetOrbitCameraPosition(camera);
    camera->pointPlane = -PlaneDot(camera->normal, *point);
    if (camera->pointPlane + PlaneDot(camera->normal, position) >= 0.0f) {
        camera->inFront = true;
    } else {
        camera->inFront = false;
    }
}

void UpdateFieldCameraYawTransition(FieldView* camera, StateEvent*) {
    f32 difference = camera->targetYaw - camera->startYaw;
    camera->SetYaw(camera->targetYaw - difference * (camera->yawTimer * camera->yawTimer) / 225.0f);
    if (camera->yawTimer == 0) {
        camera->SetYaw(camera->targetYaw);
        EnterFieldCameraState(camera, 0);
    } else {
        --camera->yawTimer;
    }
}

bool AdvanceFieldCameraPosition(FieldView* camera) {
    if (camera->timer <= 0) {
        camera->settings.position = camera->to;
        return true;
    }
    Vec point;
    Vec step;
    point = camera->settings.position;
    PSVECSubtract(&camera->to, &camera->from, &step);
    PSVECScale(&step, &step, 1.0f / camera->duration);
    PSVECAdd(&point, &step, &point);
    camera->settings.position = point;
    --camera->timer;
    return false;
}

void RestoreFieldCameraSnapshot(FieldView* camera) {
    if (camera->saved) {
        f32 yaw = camera->lookRotation.y + camera->settings.rotation.y;
        Vec next = camera->snapshot.Rotation(yaw);
        camera->lookRotation = origin;
        camera->settings.position = camera->snapshot.position;
        camera->settings.target = camera->snapshot.target;
        camera->settings.rotation = next;
        camera->orbitRotation = camera->snapshot.orbit;
        camera->settings.distance = camera->snapshot.distance;
        camera->saved = false;
    }
}

void RotateFieldCameraFromStick(FieldView* camera) {
    f32 stick = Field<s8>(padCopyStatus, 0x1A) / 256.0f;
    f32 square = stick * stick;
    f32 yaw = stick >= 0.0f ? square : -square;
    f32 angle = camera->settings.rotation.y;
    angle += yaw;
    camera->SetYaw(angle);
}
}

FieldView::~FieldView() {}
