#include "data/formats.h"
#include "data/layout.h"
#include "game/IdMapController.h"

#include <cmath>

namespace awl::data {

Buffer convertRoutes(Bytes data) {
    static_assert(sizeof(IdResource) == 28 && sizeof(PathNode) == 20 && sizeof(IdPair) == 8);
    // PTH stores three adjacent tables. Every reference is a byte offset
    // relative to its target table, including RouteStep::point.
    constexpr std::size_t stepSize = 8;
    const auto points = be32(data, 4) * sizeof(PathNode);
    const auto links = be32(data, 8) * stepSize;
    const auto keys = be32(data, 12) * sizeof(IdPair);
    const auto nodes = sizeof(IdResource);
    const auto steps = nodes + points;
    const auto pairs = steps + links;
    if (be32(data, 0) != 0xf0e1f4e8 || be32(data, 16) != nodes || be32(data, 20) != steps ||
        be32(data, 24) != pairs || data.size() != pairs + keys) {
        throw std::runtime_error("Invalid PTH point, link or key table size");
    }
    for (auto at = nodes; at < steps; at += sizeof(PathNode)) {
        const auto count = be32(data, at + 12);
        const auto offset = be32(data, at + 16);
        // Each route search node has eight slots for outgoing links.
        if (count > 8 || offset % stepSize || offset + count * stepSize > links ||
            !std::isfinite(bef32(data, at)) || !std::isfinite(bef32(data, at + 4))) {
            throw std::runtime_error("Invalid PTH point at byte " + std::to_string(at));
        }
    }
    auto checkPoint = [&](std::size_t at) {
        const auto offset = be32(data, at);
        if (offset % sizeof(PathNode) || offset >= points) {
            throw std::runtime_error("Invalid PTH point reference at byte " + std::to_string(at));
        }
    };
    for (auto at = steps; at < pairs; at += stepSize) {
        checkPoint(at);
        const auto cost = bef32(data, at + 4);
        if (!std::isfinite(cost) || cost < 0) {
            throw std::runtime_error("Invalid PTH link cost at byte " + std::to_string(at));
        }
    }
    for (auto at = pairs; at < data.size(); at += sizeof(IdPair)) checkPoint(at + 4);

    // All fields, including coordinates and costs, are 32-bit words.
    Buffer image(data.size());
    for (std::size_t at = 0; at < data.size(); at += 4) write(image, at, be32(data, at));
    return image;
}
} // namespace awl::data
