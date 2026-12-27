#ifndef GAME_COLLISION_H
#define GAME_COLLISION_H

#include "dolphin/mtx.h"

template <class T>
struct CollisionNode {
    T min[3];
    T max[3];
    CollisionNode* children[4];
    u32 faceCount;
    u32 vertexCount;
    u32 extraCount;
    u16* faces; // flags followed by three indices per face
    T* vertices; // three floats or four signed shorts per vertex
    void* extraData;

    void FixPointers(void* base);
    bool HasChildren() const;
    void Relocate(void* base);
};

typedef CollisionNode<s16> PackedNode;
typedef CollisionNode<f32> FloatNode;

struct CollisionRecord;

// The node tree follows the eight-byte header. Offsets become native
// pointers in place on the 32-bit target.
struct CollisionFile {
    void Relocate();
    void* Root();
    void Select(const Vec* point, CollisionRecord* result);

    u32 marker;
    u8 type;
    u8 shift;
    u8 flag;
    u8 reserved;
};

struct CollisionHandler;

struct CollisionRecord {
    enum { AllSurfaces = 0x10000 };

    static CollisionRecord* Fallback();
    bool Locate(const Vec* point, Vec* triangle, u32* flags);
    bool Locate(const Vec* point, Vec* triangle);
    u32 FaceCount();
    void Triangle(u32 index, Vec* triangle);
    // Returns the first crossing in face order.
    bool Intersect(Vec* from, Vec* to, Vec* triangle, u32* flags);
    bool Nearest(Vec* point, Vec* triangle, u32* flags);
    bool NearestHeight(Vec* result, Vec* point);
    bool Move(const Vec* from, const Vec* to, Vec* result, u32 mask, u32 flags, u32* contact, f32 radius);
    bool MoveTransformed(Vec* result, const Vec* from, const Vec* to, u32 mask, u32 flags, const Mtx world, const Mtx inverse, u32* contact, f32 movingRadius);
    void SetSphere();
    // Writes the min and max corners to two consecutive vectors.
    void Bounds(Vec* result, u32 mask);
    f32 Distance(Vec* point, u32 mask);
    bool Adjust(Vec* result, Vec* from, Vec* to, f32 radius);
    bool Slide(Vec* result, const Vec* from, const Vec* to, f32 radius);
    void Prepare();
    void Select(const Vec* point, PackedNode* node, f32 scale);
    void Select(const Vec* point, FloatNode* node, f32 scale);

    void* node;
    s32 type;
    f32 scale;
    bool flag;
    CollisionHandler* handler;
    Vec center;
    f32 radius;
};

#endif
