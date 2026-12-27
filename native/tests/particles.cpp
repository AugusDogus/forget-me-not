#include "disc.h"
#include "sdk/gx.h"
#include "sdk/particles.h"
#include "sdk/particles_hal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

extern "C" {
void psDispParticles(u32, u32);
void psInterpretParticles(u32);
void psRunGenerators(u32);
void psSetBillboardCamera(HSD_CObj*);
void psKillFamily(u16, s32);
HSD_psAppSRT* psAddGeneratorAppSRT(HSD_Generator*, s32);
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void camera() {
    auto* object = HSD_CObjAlloc();
    Vec eye{0, 20, 200}, center{}, up{0, 1, 0};
    HSD_CObjSetEyePosition(object, &eye);
    HSD_CObjSetInterest(object, &center);
    HSD_CObjSetUpVector(object, &up);
    psSetBillboardCamera(object);
    check(HSD_CObjSetCurrent(object) && HSD_CObjGetCurrent() == object,
          "Particle camera was not selected");
    Mtx view, actual;
    C_MTXLookAt(view, &eye, &up, &center);
    HSD_CObjGetViewingMtx(object, actual);
    check(!std::memcmp(view, actual, sizeof(view)), "Particle camera lost its look-at transform");
    view[0][3] = 3;
    AwlSetParticleView(object, view);
    HSD_CObjSetEyePosition(object, &center);
    HSD_CObjSetCurrent(object);
    HSD_CObjGetViewingMtx(object, actual);
    check(!std::memcmp(view, actual, sizeof(view)), "The game view was replaced by the HAL camera");
}

void runGenerator(s32 bank, s32 id) {
    // These common effects use a shared transform in ObjectEffect.cpp.
    constexpr std::array transformed{6, 7, 9, 11, 17, 20, 21, 22, 29};
    const auto link = bank == 0 ? 0 : id + 1;
    auto* gen = psStartGenerator(link, bank, id);
    check(gen, "Could not start a retail particle generator");
    if (bank == 0 && std::ranges::find(transformed, id) != transformed.end()) {
        check(psAddGeneratorAppSRT(gen, 0), "Failed to attach a shared particle transform");
    }
    const auto before = awl::gx::stats();
    for (int tick = 0; tick < 360; ++tick) {
        psInterpretParticles(0);
        psRunGenerators(0);
        for (u32 pass = 0; pass < 3; ++pass) psDispParticles(0xffff, pass);
        unsigned count = 0;
        for (auto* p = psGetParticleList(link); p; p = p->next) {
            check(++count <= psParticleCount && p->bank == bank && p->linkNo == link,
                  "Particle links or live counts are inconsistent");
            check(std::isfinite(p->pos.x) && std::isfinite(p->pos.y) && std::isfinite(p->pos.z) &&
                      std::isfinite(p->size), "Particle command produced a non-finite transform");
            check(p->poseNum < psTexBanks[bank][p->texGroup]->num, "Invalid particle texture frame");
        }
        check(count == psParticleCount, "An emitted particle was lost during sorting");
    }
    const auto after = awl::gx::stats();
    check(!after.unsupported && after.draws > before.draws &&
              after.vertices - before.vertices == 4 * (after.draws - before.draws),
          "A retail generator failed to submit textured quads to GX");
    psKillAllParticles();
    psKillAllGenerators();
    check(!psParticleCount && !psGeneratorCount && !psAppSRTCount,
          "Particle teardown leaked particles, generators or transforms");
}

s32 load(awl::Bytes code, awl::Bytes textures, awl::Bytes references) {
    const u32 sizes[] = {static_cast<u32>(code.size()), static_cast<u32>(textures.size()),
                         static_cast<u32>(references.size())};
    return AwlLoadParticleBank(code.data(), textures.data(), references.data(), sizes);
}

void bank(const awl::Disc& disc, const std::string& name, s32 index, s32 count) {
    const auto code = disc.file(name + ".ptl");
    const auto images = disc.file(name + ".txg");
    const auto refs = disc.file(name + ".ref");
    check(load(code, images, refs) == index && psCmdCounts[index] == count,
          "Incorrect particle bank number or command count");
    const auto* commands = psCmdBanks[index];
    auto reject = [&](awl::Bytes ptl, awl::Bytes txg, awl::Bytes ref) {
        try {
            load(ptl, txg, ref);
        } catch (const std::runtime_error&) {
            check(psCmdBanks[index] == commands, "Invalid input replaced an active particle bank");
            return;
        }
        throw std::runtime_error("Malformed particle bank reached HAL");
    };
    reject(code.first(12), images, refs);
    reject(code, images.first(24), refs);
    std::vector<u8> bad(refs.begin(), refs.end());
    bad[0] = 0xff;
    reject(code, images, bad);
    for (s32 id = 0; id < count; ++id) runGenerator(index, id);
}

void pools() {
    check(!psStartGenerator(-1, 0, 0) && !psStartGenerator(8, 0, 0) &&
              !psStartGenerator(0, -1, 0) && !psStartGenerator(0, 0, -1) &&
              !psStartGenerator(0, 1, 6), "An invalid link, bank or command was accepted");
    for (int i = 0; i < 16; ++i) check(psStartGenerator(4, 0, 0), "Generator pool too small");
    check(!psStartGenerator(4, 0, 0), "Generator pool exceeded the game limit");
    psRunGenerators(1u << (16 + 4));
    check(!psParticleCount && psGeneratorCount == 16, "Paused generators emitted particles");
    psRunGenerators(0);
    auto* particle = psGetParticleList(4);
    check(particle, "Resumed generators failed to emit");
    const auto id = particle->idnum;
    psKillFamily(id, 4);
    check(psGeneratorCount == 15 && psParticleCount, "Killing a family affected other generators");
    for (auto* p = psGetParticleList(4); p; p = p->next) {
        check(p->idnum != id, "A killed generator left live children");
    }
    psKillAllParticles();
    psKillAllGenerators();

    // Set x to 1.5 with an inline big-endian float, then wait ten ticks.
    u8 script[] = {0x81, 0x3f, 0xc0, 0, 0, 10};
    psEmitParticle(0, 0, 0, 0, script, 5, 0, nullptr, 0, 0, 0, 0, 0, 0, 1, 0, 1);
    auto* p = psGetParticleList(0);
    check(p && p->pos.x == 1.5f && p->cmdWait == 10, "Inline particle float was byte-swapped");
    psKillAllParticles();
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    psInit(1500);
    psInitGenerators(16);
    check(psInitAppSRT(8, 0x74) == 8, "Failed to initialize particle transforms");
    camera();
    bank(disc, "common", 0, 30);
    bank(disc, "map", 1, 6);
    pools();
    for (s32 index : {0, 1}) {
        AwlUnloadParticleBank(index);
        check(!psStartGenerator(0, index, 0) && !psTexBanks[index] && !psRefBanks[index],
              "A cleared bank still references a released game file");
    }
    HSD_CObjEndCurrent();
    check(!HSD_CObjGetCurrent(), "Particle camera remained current after rendering");
} catch (const std::exception& error) {
    std::cerr << "Particle test failed. " << error.what() << '\n';
    return 1;
}
