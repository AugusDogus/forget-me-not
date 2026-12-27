#include <cassert>
#include <cmath>
#include <cstdint>

#include "game/Collision.h"
#include "game/CollisionEdge.h"
#include "game/ObjectTree.h"

namespace {

void expect(Vec v, f32 x, f32 y, f32 z) {
    assert(std::fabs(v.x - x) < 0.0001f);
    assert(std::fabs(v.y - y) < 0.0001f);
    assert(std::fabs(v.z - z) < 0.0001f);
}

template <class T>
T* offset(T* p, const void* base) {
    return reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(base));
}

void trees() {
    struct Objects {
        ObjectTreeData data;
        ObjectNode leaf;
    } objects = {};
    objects.data.format = ObjectTreeData::Positions;
    objects.data.root.children[3] = offset(&objects.leaf, &objects);
    objects.data.root.count = objects.leaf.count = 1;
    objects.leaf.positions[0] = {3, 0, {4, 5, 6}};
    ObjectTree tree(&objects);
    objects.data.Relocate();
    assert(tree.data == &objects.data);
    assert(!tree.data->root.Leaf() && !tree.data->root.Child(0));
    assert(tree.data->root.Child(3) == &objects.leaf && objects.leaf.Leaf());
    assert(!objects.leaf.Child(4));
    expect(objects.leaf.Position(0)->position, 4, 5, 6);

    struct Map {
        CollisionFile file;
        PackedNode root;
        PackedNode leaves[4];
        u16 faces[4];
        s16 vertices[12];
    } map = {};
    map.file.type = 1;
    map.file.shift = 2;
    map.file.flag = 1;
    map.root.min[0] = -16;
    map.root.max[0] = 32;
    map.root.min[2] = -8;
    map.root.max[2] = 32;
    for (u32 i = 0; i < 4; ++i) {
        map.root.children[i] = offset(&map.leaves[i], &map.file);
        map.leaves[i].faces = offset(map.faces, &map.leaves[i]);
        map.leaves[i].vertices = offset(map.vertices, &map.leaves[i]);
    }
    map.file.Relocate();
    map.file.Relocate();
    assert(map.file.Root() == &map.root);
    for (u32 i = 0; i < 4; ++i) {
        // Equal to the midpoint goes to the high half on each axis.
        Vec point = {i & 1 ? 2.0f : 1.99f, 0, i & 2 ? 3.0f : 2.99f};
        CollisionRecord r = {};
        map.file.Select(&point, &r);
        assert(r.node == &map.leaves[i] && r.scale == 0.25f && r.type == 1 && r.flag);
        assert(map.leaves[i].faces == map.faces && map.leaves[i].vertices == map.vertices);
    }
}

void queries(CollisionRecord& r) {
    assert(r.FaceCount() == 2);
    Vec tri[3], closest, bounds[2];
    u32 flags = 0;
    Vec point = {2, 9, 1};
    assert(r.Locate(&point, tri, &flags) && flags == 1);
    expect(tri[1], 10, 20, 0);
    assert(r.Locate(&point, tri));
    r.Triangle(1, tri);
    expect(tri[0], 0, 4, -5);
    expect(tri[2], 0, 4, -3);
    r.Bounds(bounds, 1);
    expect(bounds[0], 0, 0, 0);
    expect(bounds[1], 10, 30, 10);
    r.Bounds(bounds, 2);
    expect(bounds[0], 0, 4, -5);
    expect(bounds[1], 4, 4, -3);
    r.Bounds(bounds, 4);
    expect(bounds[0], 0, 0, 0);
    expect(bounds[1], 0, 0, 0);
    r.Bounds(bounds, CollisionRecord::AllSurfaces);
    expect(bounds[0], 0, 0, -5);
    expect(bounds[1], 10, 30, 10);

    // Inside tests precede filtering. Distance outside uses only matching edges.
    assert(r.Distance(&point, 2) == 0);
    Vec below = {1, 99, -1};
    assert(r.Distance(&below, 1) == 1);
    assert(r.Distance(&below, 4) == 0);
    assert(r.Nearest(&below, tri, &flags) && flags == 1);
    assert(r.NearestHeight(&closest, &below));
    expect(closest, 1, 2, 0);

    // The segment crosses face 1 before face 0. Intersect returns file order.
    Vec from = {1, 0, -8}, to = {1, 0, 1};
    assert(r.Intersect(&from, &to, tri, &flags) && flags == 1);
    expect(tri[2], 0, 30, 10);
    closest.y = 7;
    assert(r.Adjust(&closest, &from, &to, 2));
    expect(closest, 1, 7, 0);
    assert(r.Adjust(&closest, &to, &from, 2));
    expect(closest, 1, 7, -5);
    r.SetSphere();
    expect(r.center, 5, 15, 2.5f);
    assert(std::fabs(r.radius - std::sqrt(306.25f)) < 0.0001f);
}

void formats() {
    u16 faces[] = {1, 0, 1, 2, 2, 3, 4, 5};
    f32 vertices[] = {0, 0, 0, 10, 20, 0, 0, 30, 10, 0, 4, -5, 4, 4, -5, 0, 4, -3};
    s16 packed[24] = {};
    for (u32 i = 0; i < 18; ++i) {
        packed[i + i / 3] = s16(2 * vertices[i]);
    }
    FloatNode a = {{0, 0, -5}, {10, 30, 10}, {}, 2, 6, 0, faces, vertices, nullptr};
    PackedNode b = {{0, 0, -10}, {20, 60, 20}, {}, 2, 6, 0, faces, packed, nullptr};
    Vec pos = {};
    CollisionRecord first = {}, second = {};
    first.Select(&pos, &a, 1);
    second.Select(&pos, &b, 0.5f);
    second.type = 1;
    queries(first);
    queries(second);

    CollisionRecord* empty = CollisionRecord::Fallback();
    Vec out;
    assert(empty->FaceCount() == 0);
    assert(!empty->NearestHeight(&out, &pos));
    expect(out, 0, 0, 0);
    empty->SetSphere();
    assert(empty->radius == 0);
    assert(first.FaceCount() == 2);
}

void movement() {
    u16 faces[] = {0x2001, 0, 1, 2, 0x2001, 3, 4, 5};
    f32 vertices[] = {0, 0, 0, 10, 0, 0, 0, 0, 10, 10, 0, 1, 0, 0, 1, 10, 0, -9};
    FloatNode node = {{0, 0, 0}, {10, 0, 10}, {}, 1, 6, 0, faces, vertices, nullptr};
    Vec from = {3, 9, -2}, to = {3, 8, -0.25f}, result;
    CollisionRecord r = {};
    r.Select(&from, &node, 1);
    r.SetSphere();
    u32 contact = 0;
    assert(!r.Move(&from, &to, &result, 2, 0, &contact, 1));
    expect(result, 3, 8, -0.25f);
    assert(contact == 0);
    assert(r.Move(&from, &to, &result, 1, 0, &contact, 1));
    expect(result, 3, 8, -1.01f);
    assert(contact == 0x2001);
    assert(r.Move(&from, &to, &result, 1, 1, nullptr, 1));
    expect(result, 3, 9, -2);
    assert(!r.Slide(&result, &from, &to, 1));

    from = {3, 5, 2};
    to = {3, 1, 0.25f};
    assert(r.Move(&from, &to, &result, 1, 2, nullptr, 1));
    expect(result, 3, 5, 2);
    assert(!r.Move(&from, &to, &result, 1, 4, nullptr, 1));
    expect(result, 3, 1, 0.25f);
    assert(r.Slide(&result, &from, &to, 1));
    expect(result, 3, 1, 1.01f);

    // Two facing walls one unit apart cannot fit a radius-one actor.
    from = {3, 5, 0.5f};
    node.faceCount = 2;
    assert(r.Slide(&result, &from, &to, 1));
    expect(result, 3, 5, 0.5f);
    node.faceCount = 1;
    to = {-0.3f, 8, 0.4f};
    assert(r.Slide(&result, &from, &to, 1));
    expect(result, -0.606f, 0, 0.808f);
    faces[0] = 0;
    assert(!r.Slide(&result, &from, &to, 1));
    expect(result, -0.3f, 8, 0.4f);

    Mtx world = {{1, 0, 0, 10}, {0, 1, 0, 3}, {0, 0, 1, 20}};
    Mtx inverse = {{1, 0, 0, -10}, {0, 1, 0, -3}, {0, 0, 1, -20}};
    from = {13, 4, 18};
    to = {13, 7, 19.75f};
    assert(r.MoveTransformed(&result, &from, &to, 0, 0, world, inverse, &contact, 1));
    expect(result, 13, 3, 18.99f);
    to.z = 100;
    assert(!r.MoveTransformed(&result, &from, &to, 0, 0, world, inverse, &contact, 1));
    expect(result, 13, 7, 100);
}

void edges() {
    Vec a = {0, 0, 0}, b = {8, 0, 0}, p = {2, 0, -3};
    CollisionEdge edge;
    edge.Set(&a, &b);
    assert(edge.Distance(&p) == 3 && edge.Project(&p) == 0.25f);
    LineXZ line;
    line.SetLine(&a, &b);
    assert(line.DistanceXZ(&p) == 3);
    edge.Set(&a, &a);
    assert(edge.Distance(&p) == 0 && edge.Project(&p) == 0);
    Vec result = {0, 42, 0};
    assert(PushOutsideXZ(&a, &a, &result, 2));
    expect(result, 0, 42, 2.01f);
    assert(!PushOutsideXZ(&b, &a, &result, 8));
    assert(DeflectXZ(&a, &a, &a, &result, 4));
    expect(result, 0.2f, 42, 0);
    Vec z = {0, 0, 1};
    assert(IntersectLinesXZ(&result, &a, &b, &p, &z));
    expect(result, 2, 42, 0);
    assert(!IntersectLinesXZ(&result, &a, &z, &b, &z));
    Vec square[] = {{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}};
    for (int x = -2; x <= 2; ++x) {
        for (int y = -2; y <= 2; ++y) {
            Vec other[4];
            for (int i = 0; i < 4; ++i) {
                other[i] = {square[3 - i].x + x, 10, square[3 - i].z + y};
            }
            assert(OverlapXZ(square, 4, other, 4) == (std::abs(x) <= 1 && std::abs(y) <= 1));
        }
    }
}
}

void testCollision() {
    trees();
    formats();
    movement();
    edges();
}
