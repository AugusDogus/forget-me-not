// Exercise the original in-place readers with host-endian copies from spatial.py.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/Collision.h"
#include "game/ObjectTree.h"

namespace {
struct Counts {
    u32 objects, objectNodes, transforms, positions;
    u32 packed, floating, collisionNodes, leaves, faces, vertices;
};

u32 visitObjects(const ObjectNode* node, u32 format, Counts& counts) {
    ++counts.objectNodes;
    if (!node->Leaf()) {
        u32 total = 0;
        for (u32 i = 0; i < 4; ++i) {
            const ObjectNode* child = node->Child(i);
            if (child) {
                total += visitObjects(child, format, counts);
            }
        }
        assert(total == node->count);
    } else if (format == ObjectTreeData::Transforms) {
        for (u32 i = 0; i < node->count; ++i) {
            const ObjectPoint* point = node->Point(i);
            for (const auto& row : point->transform) {
                for (f32 value : row) {
                    assert(std::isfinite(value));
                }
            }
        }
        counts.transforms += node->count;
    } else {
        assert(format == ObjectTreeData::Positions);
        for (u32 i = 0; i < node->count; ++i) {
            const Vec& p = node->Position(i)->position;
            assert(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z));
        }
        counts.positions += node->count;
    }
    return node->count;
}

template <class T>
void visitCollision(CollisionFile* file, CollisionNode<T>* node, Counts& counts) {
    ++counts.collisionNodes;
    if (node->HasChildren()) {
        for (auto* child : node->children) {
            assert(child);
            visitCollision(file, child, counts);
        }
        return;
    }
    ++counts.leaves;
    counts.faces += node->faceCount;
    counts.vertices += node->vertexCount;

    f32 scale = 1.0f / (1 << file->shift);
    Vec center = {(node->min[0] + node->max[0]) * scale / 2, 0,
                  (node->min[2] + node->max[2]) * scale / 2};
    CollisionRecord record = {};
    file->Select(&center, &record);
    assert(record.type == file->type && record.flag == (file->flag != 0));
    assert(record.node == node && record.scale == scale);
    assert(record.FaceCount() == node->faceCount);
    record.SetSphere();
    assert(std::isfinite(record.radius) && record.radius >= 0);

    const u32 stride = file->type == 1 ? 4 : 3;
    for (u32 face = 0; face < node->faceCount; ++face) {
        Vec triangle[3];
        record.Triangle(face, triangle);
        for (u32 j = 0; j < 3; ++j) {
            u16 index = node->faces[face * 4 + j + 1];
            assert(index < node->vertexCount);
            const T* v = node->vertices + index * stride;
            assert(triangle[j].x == v[0] * scale && triangle[j].y == v[1] * scale &&
                   triangle[j].z == v[2] * scale);
        }
    }
}

void checkFile(void* data, Counts& counts) {
    u32 magic = *static_cast<u32*>(data);
    if (magic == 0xEDEFF1F4) {
        ++counts.objects;
        ObjectTree tree(data);
        tree.data->Relocate();
        visitObjects(&tree.data->root, tree.data->format, counts);
        return;
    }
    assert(magic == 0xE7E3F1F4);
    CollisionFile* file = static_cast<CollisionFile*>(data);
    file->Relocate();
    file->Relocate();
    if (file->type == 1) {
        ++counts.packed;
        visitCollision(file, static_cast<PackedNode*>(file->Root()), counts);
    } else {
        assert(file->type == 0);
        ++counts.floating;
        visitCollision(file, static_cast<FloatNode*>(file->Root()), counts);
    }
}
}

void testRetailTrees() {
    Counts counts = {};
    u32 width, length;
    assert(std::fread(&width, sizeof(width), 1, stdin) == 1 && width == sizeof(void*));
    while (std::fread(&length, sizeof(length), 1, stdin) == 1) {
        assert(length >= 8 && length < 1024 * 1024);
        std::vector<u8> bytes(length);
        assert(std::fread(bytes.data(), 1, length, stdin) == length);
        checkFile(bytes.data(), counts);
    }
    assert(std::feof(stdin));
    assert(counts.objects == 492 && counts.objectNodes == 5603);
    assert(counts.transforms == 24299 && counts.positions == 4582);
    assert(counts.packed == 147 && counts.floating == 158);
    assert(counts.collisionNodes == 3909 && counts.leaves == 3008);
    assert(counts.faces == 166820 && counts.vertices == 124862);
    std::puts("Verified 492 object trees and 305 collision files with 166820 triangles");
}
