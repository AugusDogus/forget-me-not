#include "data/formats.h"
#include "data/layout.h"
#include "game/ObjectTree.h"

#include <algorithm>
#include <utility>

namespace awl::data {
namespace {
// Retail OQT nodes are contiguous in depth-first order. A branch counts
// its descendants but only leaves carry positions or affine transforms.
struct Tree {
    Bytes source;
    std::size_t stride;
    Buffer image;
    std::size_t cursor = 8;

    std::size_t nextOffset() const {
        constexpr auto mask = alignof(ObjectNode) - 1;
        return (image.size() + mask) & ~mask;
    }

    u32 node(std::size_t offset, unsigned depth) {
        // Game traversals keep a fixed stack of 16 node/branch pairs.
        if (depth >= 16 || offset != cursor) {
            throw std::runtime_error("Invalid OQT branch at byte " + std::to_string(offset));
        }
        const auto header = slice(source, offset, 44);
        cursor += header.size();
        ObjectNode out{};
        for (unsigned i = 0; i < 2; ++i) {
            const auto pos = i * 12;
            out.bounds[i] = {bef32(header, pos), bef32(header, pos + 4), bef32(header, pos + 8)};
        }
        out.count = be32(header, 40);
        const auto start = nextOffset();
        image.resize(start + sizeof(ObjectNode));
        std::size_t total = 0;
        for (unsigned i = 0; i < 4; ++i) {
            const auto child = be32(header, 24 + 4 * i);
            if (!child) continue;
            // ObjectNode::Relocate adds the final file base after allocation.
            out.children[i] = reinterpret_cast<ObjectNode*>(nextOffset());
            total += node(child, depth + 1);
        }
        write(image, start, out);
        if (out.Leaf()) {
            const auto records = slice(source, cursor, stride * out.count);
            cursor += records.size();
            const auto begin = start + offsetof(ObjectNode, points);
            image.resize(std::max(image.size(), begin + records.size()));
            for (std::size_t i = 0; i < records.size(); i += stride) {
                write(image, begin + i, be16(records, i));
                write(image, begin + i + 2, be16(records, i + 2));
                for (std::size_t j = 4; j < stride; j += 4) {
                    write(image, begin + i + j, bef32(records, i + j));
                }
            }
        } else if (total != out.count) {
            throw std::runtime_error("Incorrect OQT descendant count at byte " + std::to_string(offset));
        }
        return out.count;
    }
};
} // namespace

Buffer convertObjectTree(Bytes data) {
    static_assert(sizeof(ObjectPoint) == 52 && sizeof(ObjectPosition) == 16);
    const auto marker = be32(data, 0);
    const auto format = be32(data, 4);
    if (marker != 0xedeff1f4 ||
        (format != ObjectTreeData::Transforms && format != ObjectTreeData::Positions)) {
        throw std::runtime_error("Invalid OQT marker or point format");
    }
    const auto stride = format == ObjectTreeData::Transforms ? sizeof(ObjectPoint) : sizeof(ObjectPosition);
    Tree tree{data, stride, Buffer(offsetof(ObjectTreeData, root))};
    write(tree.image, 0, marker);
    write(tree.image, 4, format);
    tree.node(8, 0);
    return std::move(tree.image);
}
} // namespace awl::data
