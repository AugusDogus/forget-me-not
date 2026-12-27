#include "data/formats.h"
#include "disc.h"
#include "game/ObjectTree.h"

#include <iostream>
#include <stdexcept>

namespace {
using awl::be16;
using awl::be32;
using awl::bef32;
using awl::Bytes;
using awl::data::Buffer;
using awl::data::convertObjectTree;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void verifyNode(const ObjectNode& node, Bytes raw, u32 offset, u32 format) {
    const auto header = raw.subspan(offset);
    check(node.count == be32(header, 40), "OQT descendant count changed");
    for (unsigned i = 0; i < 2; ++i) {
        const auto at = i * 12;
        const auto& bounds = node.bounds[i];
        check(bounds.x == bef32(header, at) && bounds.y == bef32(header, at + 4) &&
                  bounds.z == bef32(header, at + 8), "OQT bounds changed");
    }
    for (unsigned i = 0; i < 4; ++i) {
        const auto child = be32(header, 24 + 4 * i);
        check(bool(node.Child(i)) == bool(child), "Sparse OQT branch changed");
        if (child) verifyNode(*node.Child(i), raw, child, format);
    }
    if (!node.Leaf()) return;
    for (u32 i = 0; i < node.count; ++i) {
        if (format == ObjectTreeData::Positions) {
            const auto row = header.subspan(44 + i * 16);
            const auto& point = *node.Position(i);
            check(point.id == be16(row, 0) && point.field02 == be16(row, 2) &&
                      point.position.x == bef32(row, 4) && point.position.y == bef32(row, 8) &&
                      point.position.z == bef32(row, 12), "OQT position changed");
        } else {
            const auto row = header.subspan(44 + i * 52);
            const auto& point = *node.Point(i);
            check(point.id == be16(row, 0) && point.field02 == be16(row, 2), "OQT point ID changed");
            for (unsigned k = 0; k < 12; ++k) {
                check(point.transform[k / 4][k % 4] == bef32(row, 4 + 4 * k), "OQT matrix changed");
            }
        }
    }
}

void verify(Bytes raw) {
    auto image = convertObjectTree(raw);
    auto* data = reinterpret_cast<ObjectTreeData*>(image.data());
    check(data->marker == be32(raw, 0) && data->format == be32(raw, 4),
          "OQT header was relocated before allocation");
    ObjectTree tree(image.data());
    check(tree.data == data && data->marker == 0xffffffff, "ObjectTree failed to relocate");
    data->Relocate();
    verifyNode(data->root, raw, 8, data->format);
}

void malformed(Bytes raw) {
    auto reject = [](Bytes bytes) {
        try {
            convertObjectTree(bytes);
        } catch (const std::runtime_error&) {
            return;
        }
        throw std::runtime_error("Malformed OQT reached the game");
    };
    reject(raw.first(51));
    reject(raw.first(raw.size() - 1));
    for (const auto at : {0, 4, 32, 48}) {
        Buffer bytes(raw.begin(), raw.end());
        bytes[at] = 0xff;
        reject(bytes);
    }
    Buffer cycle(raw.begin(), raw.end());
    cycle[35] = 8;
    reject(cycle);
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    for (const char* path : {"mapleaf-s0.oqt", "mapleaf-s3.oqt", "map1-p-plant.oqt",
                             "map1-p-ptcl.oqt", "star0-1.oqt", "maplamp.oqt"}) {
        verify(disc.file(path));
    }
    malformed(disc.file("mapleaf-s0.oqt"));
} catch (const std::exception& error) {
    std::cerr << "Object tree test failed. " << error.what() << '\n';
    return 1;
}
