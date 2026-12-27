#include "game/Animation.h"

extern "C" double sin(double);
extern "C" double cos(double);

void AnimationPose::SetScale(f32 x, f32 y, f32 z) {
    flags |= 1;
    flags &= ~16;
    transform.scale.x = x;
    transform.scale.y = y;
    transform.scale.z = z;
}

void AnimationPose::SetEuler(f32 x, f32 y, f32 z) {
    flags |= 2;
    flags &= ~4;
    flags &= ~16;
    transform.rotation.x = x;
    transform.rotation.y = y;
    transform.rotation.z = z;
}

void AnimationPose::SetQuaternion(f32 x, f32 y, f32 z, f32 w) {
    flags |= 4;
    flags &= ~2;
    flags &= ~16;
    transform.rotation.x = x;
    transform.rotation.y = y;
    transform.rotation.z = z;
    transform.rotation.w = w;
}

void AnimationPose::SetTranslation(f32 x, f32 y, f32 z) {
    flags |= 8;
    flags &= ~16;
    transform.translation.x = x;
    transform.translation.y = y;
    transform.translation.z = z;
}

void AnimationPose::SetMatrix(const Mtx m) {
    flags = 16;
    PSMTXCopy(m, matrix);
}

void PoseMatrix(const AnimationPose* pose, Mtx out) {
    if (!pose) {
        PSMTXIdentity(out);
        return;
    }
    if (pose->flags & 16) {
        PSMTXCopy(pose->matrix, out);
        return;
    }
    if (pose->flags & 4) {
        PSMTXQuat(out, &pose->transform.rotation);
    } else if (pose->flags & 2) {
        f32 s, c;
        const f32 radians = 0.017453292f;
        if (pose->transform.rotation.x != 0.0f) {
            f32 angle = radians * pose->transform.rotation.x;
            s = sin(angle);
            c = cos(angle);
            out[0][0] = 1.0f;
            out[0][1] = 0.0f;
            out[0][2] = 0.0f;
            out[0][3] = 0.0f;
            out[1][0] = 0.0f;
            out[1][1] = c;
            out[1][2] = -s;
            out[1][3] = 0.0f;
            out[2][0] = 0.0f;
            out[2][1] = s;
            out[2][2] = c;
            out[2][3] = 0.0f;
        } else {
            PSMTXIdentity(out);
        }
        if (pose->transform.rotation.y != 0.0f) {
            f32 angle = radians * pose->transform.rotation.y;
            s = sin(angle);
            c = cos(angle);
            out[0][0] = c;
            out[0][1] = out[2][1] * s;
            out[0][2] = out[2][2] * s;
            out[2][0] = -s;
            out[2][1] *= c;
            out[2][2] *= c;
        }
        if (pose->transform.rotation.z != 0.0f) {
            f32 angle = radians * pose->transform.rotation.z;
            s = sin(angle);
            c = cos(angle);
            out[1][0] = out[0][0] * s;
            out[0][0] *= c;
            f32 y = out[1][1];
            out[1][1] = out[0][1] * s + y * c;
            out[0][1] = out[0][1] * c - y * s;
            y = out[1][2];
            out[1][2] = out[0][2] * s + y * c;
            out[0][2] = out[0][2] * c - y * s;
        }
    } else {
        PSMTXIdentity(out);
    }
    if (pose->flags & 1) {
        out[0][0] *= pose->transform.scale.x;
        out[1][0] *= pose->transform.scale.x;
        out[2][0] *= pose->transform.scale.x;
        out[0][1] *= pose->transform.scale.y;
        out[1][1] *= pose->transform.scale.y;
        out[2][1] *= pose->transform.scale.y;
        out[0][2] *= pose->transform.scale.z;
        out[1][2] *= pose->transform.scale.z;
        out[2][2] *= pose->transform.scale.z;
    }
    if (pose->flags & 8) {
        out[0][3] = pose->transform.translation.x;
        out[1][3] = pose->transform.translation.y;
        out[2][3] = pose->transform.translation.z;
    }
}

void AnimationPose::Blend(const AnimationPose* first, const AnimationPose* second, f32 t) {
    u8 a = !first ? 0 : first->flags;
    u8 b = !second ? 0 : second->flags;
    u8 both = a | b;
    flags = 0;
    if (both & 1) {
        BlendScale(a & 1 ? first : 0, b & 1 ? second : 0, t);
    }
    if (both & 4) {
        BlendRotation(a & 4 ? first : 0, b & 4 ? second : 0, t);
    }
    if (both & 8) {
        BlendTranslation(a & 8 ? first : 0, b & 8 ? second : 0, t);
    }
}

void AnimationPose::BlendRotation(const AnimationPose* first, const AnimationPose* second, f32 t) {
    Quaternion result;
    Quaternion identity = {0.0f, 0.0f, 0.0f, 1.0f};
    const Quaternion* a = first ? &first->transform.rotation : &identity;
    const Quaternion* b = second ? &second->transform.rotation : &identity;
    C_QUATSlerp(a, b, &result, t);
    SetQuaternion(result.x, result.y, result.z, result.w);
}

void AnimationPose::BlendScale(const AnimationPose* first, const AnimationPose* second, f32 t) {
    Vec identity = {1.0f, 1.0f, 1.0f};
    const Vec* a = first ? &first->transform.scale : &identity;
    const Vec* b = second ? &second->transform.scale : &identity;
    f32 u = 1.0f - t;
    f32 x = a->x * u + b->x * t;
    f32 y = a->y * u + b->y * t;
    f32 z = a->z * u + b->z * t;
    SetScale(x, y, z);
}

void AnimationPose::BlendTranslation(const AnimationPose* first, const AnimationPose* second, f32 t) {
    Vec identity = {0.0f, 0.0f, 0.0f};
    const Vec* a = first ? &first->transform.translation : &identity;
    const Vec* b = second ? &second->transform.translation : &identity;
    f32 u = 1.0f - t;
    f32 x = a->x * u + b->x * t;
    f32 y = a->y * u + b->y * t;
    f32 z = a->z * u + b->z * t;
    SetTranslation(x, y, z);
}
