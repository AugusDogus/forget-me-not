#include "gx_between.h"
#include "gx.h"

#ifndef AWL_AURORA
namespace awl::gx {
void setInterpolation(bool) {}
void captureMidpoint(const char*) {}
namespace between {
void begin(int, int, unsigned) {}
bool model(const void*, const void*, const float[3][4], const float[3][4]) { return false; }
void normal() {}
void skin(const void*, unsigned) {}
void wave(const float[3][4], unsigned) {}
void end() {}
} // namespace between
} // namespace awl::gx
#else

#include "gx_between_renderer.h"
#include "gx_display.h"
#include "mtx.h"
#include "dolphin/gx/GXGet.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numeric>
#include <optional>
#include <string>
#include <unordered_map>

namespace awl::gx {
namespace between {
namespace {
struct Draw {
    const void* object;
    const void* section;
    unsigned position, normal{}, arrays{};
    Mtx world;
    const void* source{};
    std::vector<Vertex> vertices;
};

struct Frame {
    int scene{}, mode{};
    unsigned width{};
    float zoom{};
    Mtx view{};
    std::vector<Draw> draws;
    std::unordered_map<const void*, std::optional<std::size_t>> instances;
    std::unordered_map<const void*, WavePatch> waves;
    std::vector<WavePatch> scrolls;
};

bool enabled, recording;
std::string screenshot;
Frame previous, current;
Draw* active;

bool withinStep(const Mtx a, const Mtx b) {
    float distance = 0;
    for (unsigned i = 0; i < 3; ++i) {
        const float delta = a[i][3] - b[i][3];
        distance += delta * delta;
    }
    // Camera cuts, warps and reused models can travel several metres in one tick.
    return distance < 4;
}

// Keep scale separate from rotation. At t=1/2 the normalized sum of the
// same-hemisphere quaternions is exactly halfway around the shorter arc.
bool rotation(const Mtx source, Quaternion& q, float scale[3]) {
    Mtx basis{};
    for (int j = 0; j < 3; ++j) {
        scale[j] = std::hypot(source[0][j], source[1][j], source[2][j]);
        if (!(scale[j] > .0001f)) return false;
        for (int i = 0; i < 3; ++i) basis[i][j] = source[i][j] / scale[j];
    }
    // Leave mirrored, sheared or collapsed objects in their current pose.
    float determinant = 0;
    for (int i = 0; i < 3; ++i) {
        const int j = (i + 1) % 3, k = (i + 2) % 3;
        determinant += basis[0][i] * (basis[1][j] * basis[2][k] - basis[1][k] * basis[2][j]);
    }
    if (!(determinant > .999f)) return false;
    C_QUATMtx(&q, basis);
    return true;
}

bool halfway(const Mtx a, const Mtx b, Mtx out, bool camera) {
    Quaternion first, second;
    float sa[3], sb[3];
    if (!withinStep(a, b) || !rotation(a, first, sa) || !rotation(b, second, sb)) return false;
    const float dot = PSQUATDotProduct(&first, &second);
    // Reject abrupt camera cuts and near half turns with an ambiguous direction.
    if (std::abs(dot) < (camera ? .98f : .05f)) return false;
    const float sign = dot < 0 ? -1.f : 1.f;
    Quaternion mid{first.x + sign * second.x, first.y + sign * second.y,
                   first.z + sign * second.z, first.w + sign * second.w};
    PSMTXQuat(out, &mid);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) out[i][j] *= std::midpoint(sa[j], sb[j]);
        out[i][3] = std::midpoint(a[i][3], b[i][3]);
    }
    return true;
}

void blendSkin(const Draw& from, const Draw& to, Patches& patches) {
    if (to.vertices.size() != from.vertices.size() || to.vertices == from.vertices) return;
    auto& skin = patches.skins.emplace_back(to.arrays, to.source);
    skin.vertices.resize(to.vertices.size());
    for (unsigned i = 0; i < to.vertices.size(); ++i) {
        const auto& a = from.vertices[i];
        const auto& b = to.vertices[i];
        auto& v = skin.vertices[i];
        for (int axis = 0; axis < 3; ++axis) {
            v.position[axis] = std::midpoint(a.position[axis], b.position[axis]);
            v.normal[axis] = std::midpoint(a.normal[axis], b.normal[axis]);
        }
    }
}

void interpolate(Patches& patches) {
    if (current.draws.empty() || previous.draws.empty() || current.scene != previous.scene ||
        current.mode != previous.mode || current.width != previous.width ||
        std::abs(current.zoom - previous.zoom) > current.zoom * .1f) return;

    Mtx view;
    const bool moving = std::memcmp(previous.view, current.view, sizeof(Mtx)) != 0;
    if (moving) {
        // Interpolate the rendered eye in world space, then invert back to a view.
        Mtx a, b, eye;
        if (!PSMTXInverse(previous.view, a) || !PSMTXInverse(current.view, b) ||
            !halfway(a, b, eye, true) || !PSMTXInverse(eye, view)) return;
    } else {
        PSMTXCopy(current.view, view);
    }
    patches.waves = std::move(current.scrolls);
    for (const auto& draw : current.draws) {
        Mtx world;
        PSMTXCopy(draw.world, world);
        bool changed = moving;
        // A shared model can be drawn many times in a different culling order.
        // Only interpolate its own pose when its identity is unambiguous.
        const auto found = previous.instances.find(draw.object);
        if (draw.object && current.instances.at(draw.object) && found != previous.instances.end() && found->second) {
            const auto& last = previous.draws[*found->second];
            if (last.section == draw.section && withinStep(last.world, draw.world)) {
                if (std::memcmp(last.world, draw.world, sizeof(Mtx)) != 0 && halfway(last.world, draw.world, world, false))
                    changed = true;
                blendSkin(last, draw, patches);
            }
        }
        if (changed) {
            auto& patch = patches.matrices.emplace_back(draw.position, draw.normal);
            PSMTXConcat(view, world, patch.matrix);
        }
    }
}
} // namespace

void begin(int scene, int mode, unsigned interval) {
    if (!enabled) return;
    recording = interval == 2 && !shouldQuit() && record();
    if (!recording) {
        previous = {};
        return;
    }
    current.scene = scene;
    current.mode = mode;
    current.width = display().width;
    current.draws.clear();
    current.instances.clear();
    current.waves.clear();
    current.scrolls.clear();
}

bool model(const void* object, const void* section, const Mtx view, const Mtx world) {
    active = nullptr;
    if (!recording) return false;
    float projection[7];
    GXGetProjectionv(projection);
    if (projection[0] != 0) return false; // Keep HUD, menus and shadow projections intact.
    if (current.draws.empty()) {
        current.zoom = projection[3];
        PSMTXCopy(view, current.view);
    } else if (std::memcmp(view, current.view, sizeof(Mtx)) != 0) return false;
    active = &current.draws.emplace_back(object, section, offset());
    PSMTXCopy(world, active->world);
    if (object) {
        auto [it, unique] = current.instances.emplace(object, current.draws.size() - 1);
        if (!unique) it->second.reset();
    }
    return true;
}

void normal() {
    if (active) active->normal = offset();
}

void skin(const void* vertices, unsigned count) {
    if (!active || !count) return;
    active->source = vertices;
    active->arrays = offset();
    active->vertices.resize(count);
    std::memcpy(active->vertices.data(), vertices, count * sizeof(Vertex));
}

void wave(const Mtx matrix, unsigned slot) {
    if (!recording) return;
    // WaveLayer owns two persistent scrolling matrices. A layer can be bound
    // more than once as the visible water sections change.
    const WavePatch now{offset(), slot, matrix[0][3], matrix[1][3]};
    current.waves.emplace(matrix, now);
    const auto last = previous.waves.find(matrix);
    if (last == previous.waves.end()) return;
    const auto& then = last->second;
    if (then.u == now.u && then.v == now.v) return;
    current.scrolls.push_back({now.end, now.slot, std::midpoint(then.u, now.u), std::midpoint(then.v, now.v)});
}

void end() {
    active = nullptr;
    if (recording) {
        Patches patches;
        interpolate(patches);
        submit(patches, screenshot.c_str());
        std::swap(current, previous);
        recording = false;
    }
    screenshot.clear();
}
} // namespace between

void setInterpolation(bool enabled) {
    if (between::enabled == enabled) return;
    between::enabled = enabled;
    between::previous = {};
    between::screenshot.clear();
}
void captureMidpoint(const char* path) {
    if (between::enabled) between::screenshot = path;
}
} // namespace awl::gx
#endif
