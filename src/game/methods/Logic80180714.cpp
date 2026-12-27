#include "game/Directions.h"

extern "C" {
double atan2(double y, double x);
extern u8 lbl_80348FC0;
}

#ifdef AWL_HOST
#include "sdk/particles.h"
#else
struct ParticleTransform {
    u8 reserved[8];
    Vec translation;
    Quaternion rotation;
    Vec scale;
    u8 status;
    u8 frame;
    u16 users;
    Mtx matrix;
};

struct ParticleGenerator {
    u8 reserved[0x14];
    u16 lifetime;
    u8 parameters[0xe];
    Vec position;
    Vec velocity;
    u8 motion[0x18];
    ParticleTransform* transform;
};
#endif

struct ParticleHandle {
    ParticleGenerator* generator;
    bool infinite;

    // Only a live generator has a velocity to cache.
    union {
        Vec initialVelocity;
    };

    explicit ParticleHandle(ParticleGenerator* source)
        : generator(source), infinite(source ? source->lifetime == 0 : false) {
        if (generator) {
            initialVelocity.x = generator->velocity.x;
            initialVelocity.y = generator->velocity.y;
            initialVelocity.z = generator->velocity.z;
        }
    }

    ParticleTransform* Transform() {
        return generator ? generator->transform : NULL;
    }

    void SetPosition(f32 x, f32 y, f32 z) {
        ParticleTransform* transform = Transform();
        if (transform) {
            transform->translation.x = x;
            transform->translation.y = y;
            transform->translation.z = z;
        } else if (generator) {
            generator->position.x = x;
            generator->position.y = y;
            generator->position.z = z;
        }
    }

    void Face(const Vec* direction) {
        f32 yaw = (f32)atan2(direction->x, direction->z);
        ParticleTransform* transform = Transform();
        if (transform) {
            transform->rotation.x = 0.0f;
            transform->rotation.y = yaw;
            transform->rotation.z = 0.0f;
            transform->rotation.w = 0.0f;
        } else if (generator) {
            Mtx rotation;
            Vec velocity;
            PSMTXRotRad(rotation, 'Y', yaw);
            PSMTXMultVec(rotation, &initialVelocity, &velocity);
            generator->velocity.x = velocity.x;
            generator->velocity.y = velocity.y;
            generator->velocity.z = velocity.z;
        }
    }
};

extern "C" void SetParticleHandlePosition(ParticleHandle* self, f32 x, f32 y, f32 z) {
    self->SetPosition(x, y, z);
}

extern "C" void SetParticleHandleFacing(ParticleHandle* self, const Vec* direction) {
    self->Face(direction);
}

extern "C" void SetParticleHandleTransform(ParticleHandle* self, const Mtx matrix) {
    ParticleTransform* transform = self->Transform();
    if (transform) {
        PSMTXCopy(matrix, transform->matrix);
        if (lbl_80348FC0 < 255) {
            transform->frame = lbl_80348FC0 + 1;
        } else {
            transform->frame = 1;
        }
    } else {
        Vec direction = unitZ;
        self->SetPosition(matrix[0][3], matrix[1][3], matrix[2][3]);
        PSMTXMultVecSR(matrix, &direction, &direction);
        self->Face(&direction);
    }
}

struct ParticleCallbacks;
extern "C" {
extern ParticleCallbacks lbl_8026AB3C;
ParticleGenerator* StartParticleGenerator(s32 link, s32 bank, s32 id);
void psSetUserFunc(ParticleGenerator* generator, ParticleCallbacks* callbacks);
ParticleTransform* AttachParticleGeneratorTransform(ParticleGenerator* generator, s32 status);

ParticleHandle StartBankParticleGenerator(void*, s32 link, s32 bank, s32 id, bool useTransform) {
    ParticleGenerator* generator = StartParticleGenerator(link, bank, id);
    if (generator) {
        psSetUserFunc(generator, &lbl_8026AB3C);
    }
    ParticleHandle handle(generator);
    if (useTransform) {
        ParticleGenerator* active = handle.generator;
        if (active && !handle.Transform()) {
            AttachParticleGeneratorTransform(active, 0);
        }
    }
    return ParticleHandle(handle);
}
}
