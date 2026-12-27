#include "sdk/particles.h"
#include "sdk/particles_hal.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>

static_assert(offsetof(ParticleGenerator, lifetime) == offsetof(HSD_Generator, genLife));
static_assert(offsetof(ParticleGenerator, link) == offsetof(HSD_Generator, linkNo));
static_assert(offsetof(ParticleGenerator, id) == offsetof(HSD_Generator, idnum));
static_assert(offsetof(ParticleGenerator, position) == offsetof(HSD_Generator, pos));
static_assert(offsetof(ParticleGenerator, velocity) == offsetof(HSD_Generator, vel));
static_assert(offsetof(ParticleGenerator, transform) == offsetof(HSD_Generator, appsrt));
static_assert(offsetof(ParticleTransform, translation) == offsetof(HSD_psAppSRT, translate));
static_assert(offsetof(ParticleTransform, rotation) == offsetof(HSD_psAppSRT, rot));
static_assert(offsetof(ParticleTransform, frame) == offsetof(HSD_psAppSRT, frame));
static_assert(offsetof(ParticleTransform, matrix) == offsetof(HSD_psAppSRT, mtx));

namespace {
std::vector<std::unique_ptr<u8[]>> allocations;
std::vector<HSD_Particle> pool;
HSD_Particle* freeParticle{};
HSD_Particle* activeParticleXLU[16]{};
s32 sortDirty[16]{};
struct psSortBucket {
    HSD_Particle* head;
    HSD_Particle* tail;
};
HSD_JObjDPtclCallback displayCallback{}, animationCallback{};
HSD_JObjPtclTargetCallback targetCallback{};
} // namespace

extern "C" {
HSD_Particle* psParticleLists[16];
u8 lbl_80348FC0 = 123;

void* HSD_MemAlloc(s32 size) {
    if (size <= 0) return nullptr;
    return allocations.emplace_back(std::make_unique<u8[]>(size)).get();
}

void HSD_Free(void* memory) {
    std::erase_if(allocations, [memory](const auto& block) { return block.get() == memory; });
}

s32 psInitParticleList(s32 count) {
    allocations.clear();
    pool.assign(std::max(0, count), {});
    std::fill_n(psParticleLists, 16, nullptr);
    std::fill_n(activeParticleXLU, 16, nullptr);
    std::fill_n(sortDirty, 16, 0);
    freeParticle = nullptr;
    for (auto& particle : pool) {
        particle.next = freeParticle;
        freeParticle = &particle;
    }
    return static_cast<s32>(pool.size());
}

#define PS_NUM_LINK 16
#define numActiveParticles psParticleCount
#define numPeakParticles psParticlePeak
#define activeParticle psParticleLists
#define HSD_ASSERT_LINE(line, cond) HSD_ASSERT("pslist.c", line, cond)
#include "particles/list.inc"

HSD_Particle* psGenerateParticle0(HSD_Particle**, s32, s32, void*, s32, u32, u16, u8*, s32,
                                  f32, f32, f32, f32, f32, f32, f32, f32, f32, s32,
                                  HSD_Generator*, s32);

HSD_Particle* psGenerateParticle(s32 link, s32 bank, s32 unused, u32 kind, u16 group, u8* code,
                                 s32 life, s32 palette, f32 x, f32 y, f32 z,
                                 f32 vx, f32 vy, f32 vz, f32 size, f32 gravity, f32 friction,
                                 HSD_Generator* generator) {
    return psGenerateParticle0(nullptr, link, bank, nullptr, unused, kind, group, code, life,
                               x, y, z, vx, vy, vz, size, gravity, friction, palette, generator, 1);
}

HSD_psAppSRT* psAddGeneratorAppSRT(HSD_Generator* generator, s32 status) {
    return psAddGeneratorAppSRT_begin(generator, status);
}

void AwlSetParticleCallback(HSD_Particle* particle, f32 parameter, s32 (*callback)(HSD_Particle*)) {
    std::memcpy(&particle->userdata, &parameter, sizeof(parameter));
    particle->callback = callback;
}

HSD_SList* HSD_SListAllocAndAppend(HSD_SList* head, void* data) {
    auto** cursor = &head;
    while (*cursor) cursor = &(*cursor)->next;
    *cursor = new HSD_SList{nullptr, data};
    return head;
}

HSD_SList* HSD_SListRemove(HSD_SList* head) {
    auto* next = head->next;
    delete head;
    return next;
}

HSD_JObj* HSD_JObjAlloc() {
    auto* joint = new HSD_JObj{};
    joint->scale = {1, 1, 1};
    PSMTXIdentity(joint->mtx);
    return joint;
}

void HSD_JObjUnref(HSD_JObj* joint) {
    if (joint && ref_DEC(joint)) delete joint;
}

void HSD_JObjSetMtxDirtySub(HSD_JObj* joint) {
    joint->flags |= 0x40;
}

void HSD_JObjSetupMatrixSub(HSD_JObj* joint) {
    Vec rotation{joint->rotate.x, joint->rotate.y, joint->rotate.z};
    HSD_MtxSRT(joint->mtx, &joint->scale, &rotation, &joint->translate, joint->scl);
    if (joint->parent) PSMTXConcat(joint->parent->mtx, joint->mtx, joint->mtx);
    joint->flags &= ~0x40;
}

HSD_Generator* hsd_8039F6CC(s32 link, s32 bank, s32 id, HSD_JObj* joint) {
    return psStartGeneratorJObjDelayed(link, bank, id, joint);
}

void HSD_JObjSetSPtclCallback(HSD_JObjDPtclCallback callback) {
    displayCallback = callback;
}

void SetJointAnimationParticleCallback(HSD_JObjDPtclCallback callback) {
    animationCallback = callback;
}

void SetJointParticleTargetCallback(HSD_JObjPtclTargetCallback callback) {
    targetCallback = callback;
}
}
