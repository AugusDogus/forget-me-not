#include "dolphin/os.h"
#include "game/Directions.h"
#include "game/OrbitCamera.h"

extern "C" {
f64 atan2(f64 y, f64 x);
bool ComputeOrbitAngleStep(f32*, f32, f32, f32);
}

inline void OrbitCamera::Detach() {
    if (target != &center) {
        PSVECAdd(target, &offset, &center);
        target = &center;
        offset = origin;
    }
}

inline void OrbitCamera::SetDistance(f32 value) {
    if (0.0f == value) {
        distance = distance > 0.0f ? 0.00001f : -0.00001f;
        OSReport("zero distance\n");
    } else {
        distance = value;
    }
}

OrbitCamera::OrbitCamera()
    : eye(origin), target(&center), center(unitZ), offset(origin), distance(1.0f), rotation(origin),
      flags(0), changed(false) {}

extern "C" void SetOrbitCameraDistance(OrbitCamera* self, f32 distance) {
    self->SetDistance(distance);
    RecomputeOrbitCameraEye(self);
}

extern "C" void SetOrbitCameraDistanceFromEye(OrbitCamera* self, f32 distance) {
    RecomputeOrbitCameraEye(self);
    self->Detach();
    self->SetDistance(distance);
    RecomputeOrbitCameraCenter(self);
}

inline void OrbitCamera::SetEye(const Vec& point) {
    eye = point;
    RecomputeCameraOrbit(*this);
}

extern "C" bool MoveOrbitCameraEyeToward(OrbitCamera* self, const Vec& point, f32 step) {
    if (0.0f == step) {
        self->SetEye(point);
        return true;
    }
    if (step < 0.0f) {
        step *= -1.0f;
    }
    RecomputeOrbitCameraEye(self);
    Vec delta;
    PSVECSubtract(&point, &self->eye, &delta);
    f32 length = PSVECMag(&delta);
    if (length <= step) {
        self->SetEye(point);
        return true;
    }
    PSVECScale(&delta, &delta, step / length);
    PSVECAdd(&self->eye, &delta, &self->eye);
    RecomputeCameraOrbit(*self);
    return false;
}

inline void OrbitCamera::SetCenter(const Vec& point) {
    RecomputeOrbitCameraEye(this);
    Detach();
    center = point;
    RecomputeCameraOrbit(*this);
}

extern "C" bool MoveOrbitCameraCenterToward(OrbitCamera* self, const Vec& point, f32 step) {
    if (0.0f == step) {
        self->SetCenter(point);
        return true;
    }
    if (step < 0.0f) {
        step *= -1.0f;
    }
    RecomputeOrbitCameraEye(self);
    self->Detach();
    Vec delta;
    PSVECSubtract(&point, &self->center, &delta);
    f32 length = PSVECMag(&delta);
    if (length <= step) {
        self->SetCenter(point);
        return true;
    }
    PSVECScale(&delta, &delta, step / length);
    PSVECAdd(&self->center, &delta, &self->center);
    RecomputeCameraOrbit(*self);
    return false;
}

extern "C" void StrafeOrbitCamera(OrbitCamera* self, f32 distance) {
    Mtx rotation;
    Vec delta = {0.0f, 0.0f, 0.0f};
    delta.x = distance;
    RecomputeOrbitCameraEye(self);
    self->Detach();
    RecomputeCameraOrbit(*self);
    PSMTXRotRad(rotation, 'y', self->rotation.y);
    PSMTXMultVec(rotation, &delta, &delta);
    PSVECAdd(&self->center, &delta, &self->center);
    RecomputeOrbitCameraEye(self);
}

inline void OrbitCamera::SetAngles(f32 pitch, f32 yaw) {
    RecomputeOrbitCameraEye(this);
    Detach();
    rotation.x = pitch;
    rotation.y = yaw;
    RecomputeOrbitCameraCenter(this);
}

extern "C" bool StepOrbitCameraPitchFromEye(OrbitCamera* self, f32 pitch, f32 step) {
    f32 delta;
    bool done = ComputeOrbitAngleStep(&delta, self->rotation.x, pitch, step);
    if (!done) {
        self->SetAngles(self->rotation.x + delta, self->rotation.y);
    } else {
        self->SetAngles(pitch, self->rotation.y);
    }
    return done;
}

extern "C" bool StepOrbitCameraYawFromEye(OrbitCamera* self, f32 yaw, f32 step) {
    f32 delta;
    bool done = ComputeOrbitAngleStep(&delta, self->rotation.y, yaw, step);
    if (!done) {
        self->SetAngles(self->rotation.x, self->rotation.y + delta);
    } else {
        self->SetAngles(self->rotation.x, yaw);
    }
    return done;
}

#ifdef AWL_HOST
extern "C" {
void SetOrbitCameraCenter(OrbitCamera* self, const Vec& target) {
    self->SetCenter(target);
}

void SetOrbitCameraAnglesFromEye(OrbitCamera* self, f32 pitch, f32 yaw) {
    self->SetAngles(pitch, yaw);
}

void TranslateOrbitCameraVertically(OrbitCamera* self, f32 delta) {
    RecomputeOrbitCameraEye(self);
    self->Detach();
    RecomputeCameraOrbit(*self);
    self->center.y += delta;
    self->eye.y += delta;
    self->changed = true;
}
}
#endif

static const f32 Pi = 3.1415927f;

static inline f32 WrapAngle(f32 angle) {
    while (angle < -Pi) {
        angle += 2.0f * Pi;
    }
    while (angle >= Pi) {
        angle -= 2.0f * Pi;
    }
    return angle;
}

extern "C" f32 WrapAngleRadians(f32 angle) {
    return WrapAngle(angle);
}

extern "C" bool ComputeOrbitAngleStep(f32* delta, f32 current, f32 target, f32 step) {
    bool done = false;
    if (0.0f == step) {
        done = true;
    } else {
        if (step < 0.0f) {
            f32 temp = current;
            current = target;
            target = temp;
        }
        if (current > target) {
            current = WrapAngle(current);
        }
        *delta = step;
        if (target >= current) {
            f64 magnitude = __fabs(step);
            if (target - current <= magnitude) {
                done = true;
            }
        } else {
            f64 magnitude = __fabs(step);
            f32 difference = current - target;
            if (difference + magnitude >= 2.0f * Pi) {
                done = true;
            }
        }
    }
    if (!done) {
        *delta = step;
    } else {
        *delta = target - current;
    }
    return done;
}

static inline void RotateOffset(OrbitCamera* self, Vec& delta) {
    Mtx pitch, yaw, combined;
    PSMTXRotRad(pitch, 'x', self->rotation.x);
    PSMTXRotRad(yaw, 'y', self->rotation.y);
    PSMTXConcat(yaw, pitch, combined);
    PSMTXMultVec(combined, &delta, &delta);
}

extern "C" void RecomputeOrbitCameraEye(OrbitCamera* self) {
    Vec delta = {0.0f, 0.0f, 0.0f};
    delta.z = self->distance;
    RotateOffset(self, delta);
    PSVECAdd(self->target, &delta, &self->eye);
}

extern "C" void RecomputeOrbitCameraCenter(OrbitCamera* self) {
    Vec delta = {0.0f, 0.0f, 0.0f};
    delta.z = self->distance;
    self->Detach();
    RotateOffset(self, delta);
    PSVECSubtract(&self->eye, &delta, &self->center);
}

extern "C" void RecomputeCameraOrbit(OrbitCamera& camera) {
    Vec delta;
    PSVECSubtract(&camera.eye, camera.target, &delta);
    camera.distance = PSVECMag(&delta);
    f32 height = delta.y;
    delta.y = 0.0f;
    camera.rotation.x = -static_cast<f32>(atan2(height, PSVECMag(&delta)));
    camera.rotation.y = static_cast<f32>(atan2(delta.x, delta.z));
}

OrbitCamera::~OrbitCamera() {}
