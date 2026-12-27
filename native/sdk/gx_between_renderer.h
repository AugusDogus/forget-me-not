#pragma once

#include <cstdint>
#include <vector>

namespace awl::gx::between {
struct MatrixPatch {
    unsigned position, normal;
    float matrix[3][4];
};

struct Vertex {
    std::int16_t position[3], normal[3];
    bool operator==(const Vertex&) const = default;
};
static_assert(sizeof(Vertex) == 12);

struct SkinPatch {
    unsigned arrays;
    const void* source;
    std::vector<Vertex> vertices;
};

struct WavePatch {
    unsigned end, slot;
    float u, v;
};

struct Patches {
    std::vector<MatrixPatch> matrices;
    std::vector<SkinPatch> skins;
    std::vector<WavePatch> waves;
};

bool record();
unsigned offset();
void submit(const Patches& patches, const char* capture);
bool waitForMidpoint();
void presentMidpoint(const char* capture);
} // namespace awl::gx::between
