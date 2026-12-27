#pragma once

#include "dolphin/mtx.h"

// The game uses these fields of HAL's generator and transform records. Keep
// the C++98 game units independent of the HAL headers and verify their native
// offsets against the actual objects in particles.cpp.
struct ParticleGenerator;
struct ParticleTransform {
    ParticleTransform* next;
    ParticleGenerator* generator;
    Vec translation;
    Quaternion rotation;
    Vec scale;
    u8 status, frame;
    u16 users;
    Mtx matrix;
};

struct ParticleGenerator {
    ParticleGenerator* next;
    u32 kind;
    f32 random, count;
    void* joint;
    u16 lifetime, type;
    u8 source, link, texture, padding;
    u16 id, particleLifetime;
    u8* commands;
    Vec position, velocity;
    f32 gravity, friction, size, radius, angle;
    u32 children;
    ParticleTransform* transform;
};

struct HSD_CObj;
struct HSD_Particle;
extern "C" {
void AwlSetParticleView(HSD_CObj* camera, const Mtx view);
void AwlSetParticleCallback(HSD_Particle* particle, f32 parameter, s32 (*callback)(HSD_Particle*));
s32 AwlLoadParticleBank(const void* commands, const void* textures, const void* references,
                        const u32 sizes[3]);
void AwlUnloadParticleBank(s32 index);
void AwlClearParticleBank(s32 index);
}
