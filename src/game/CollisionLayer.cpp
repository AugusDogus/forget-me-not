#include "game/CollisionLayer.h"
#include "game/Geometry.h"
#include "game/VectorMath.h"
#include "dolphin/os.h"

extern char mapIntersectionError[];

extern const f32 sampleDirections[8][2] = {
    {1.0f, 0.0f}, {0.707f, 0.707f}, {0.0f, 1.0f}, {-0.707f, 0.707f},
    {-1.0f, 0.0f}, {-0.707f, -0.707f}, {0.0f, -1.0f}, {0.707f, -0.707f},
};

void CollisionLayer::Select(CollisionRecord* record, const Vec* point) {
    data->Select(point, record);
}

f32 CollisionLayer::Height(Vec* point) {
    Vec triangle[3];
    CollisionRecord record;
    Vec hit;
    u32 flags;
    if (!data) {
        return 0.0f;
    }
    data->Select(point, &record);
    if (!record.Locate(point, triangle, &flags)) {
        if (record.NearestHeight(&hit, point)) {
            return hit.y;
        }
        return 0.0f;
    }
    return TriangleHeight(triangle, point);
}

bool CollisionLayer::Contains(const Vec* point, u32 mask) {
    Vec triangle[3];
    CollisionRecord record;
    u32 flags;
    if (!data) {
        return false;
    }
    data->Select(point, &record);
    if (!record.Locate(point, triangle, &flags)) {
        return false;
    }
    if (mask != CollisionRecord::AllSurfaces && !(flags & mask)) {
        return false;
    }
    return true;
}

static inline f32 PushFromEdges(CollisionRecord* record, Vec* result, Vec* point, f32 radius) {
    Vec edge[3];
    f32 distance = 0.0f;
    Vec offset;
    for (s32 i = 0; i < 8; ++i) {
        Vec test, hit, farPoint;
        f32 x = radius * sampleDirections[i][0];
        f32 z = radius * sampleDirections[i][1];
        x = point->x + x;
        z = point->z + z;
        test.x = x;
        test.z = z;
        if (!record->Locate(&test, edge)) {
            const f32 reach = 0.01f + radius;
            x = reach * sampleDirections[i][0];
            z = reach * sampleDirections[i][1];
            farPoint.x = point->x + x;
            z = point->z + z;
            farPoint.z = z;
            if (!record->Adjust(&hit, point, &farPoint, 0.0f)) {
                OSReport(mapIntersectionError);
            }
            Vec delta;
            delta.x = hit.x - test.x;
            delta.z = hit.z - test.z;
            f32 length = SquareRoot(delta.x * delta.x + delta.z * delta.z);
            if (length > distance) {
                distance = length;
                offset.x = delta.x;
                offset.z = delta.z;
            }
        }
    }
    if (distance < 0.01f) {
        CopyVector(result, point);
        return 0.0f;
    }
    CopyVector(result, point);
    result->x += offset.x;
    result->z += offset.z;
    return distance;
}

bool CollisionLayer::Constrain(Vec* result, const Vec* from, const Vec* to, bool followGround, f32 radius) {
    Vec triangle[3];
    CollisionRecord record;
    Vec position = *to;
    bool changed = false;
    f32 height;
    if (!data) {
        CopyVector(result, to);
        return false;
    }
    data->Select(to, &record);
    if (record.Locate(&position, triangle)) {
        if (followGround) {
            height = TriangleHeight(triangle, &position);
        }
    } else {
        if (followGround) {
            record.NearestHeight(&position, &position);
            height = position.y;
        }
        changed = true;
    }
    if (radius > 0.0f) {
        bool moved = false;
        if (record.flag) {
            moved = record.Slide(&position, from, &position, radius);
        } else {
            f32 last = 10000.0f;
            s32 pass;
            for (pass = 0; pass < 3; ++pass) {
                f32 distance = PushFromEdges(&record, &position, &position, radius);
                if (distance == 0.0f) {
                    break;
                }
                moved = true;
                if (distance > last) {
                    pass = 3;
                    break;
                }
                last = distance;
            }
            if (pass >= 3) {
                CopyVector(&position, from);
            }
        }
        if (moved && followGround) {
            if (record.Locate(&position, triangle)) {
                height = TriangleHeight(triangle, &position);
            } else {
                record.NearestHeight(&position, &position);
                height = position.y;
            }
        }
        changed |= moved;
    }
    CopyVector(result, &position);
    if (followGround) {
        result->y = height;
    }
    return changed;
}

bool CollisionLayer::Move(Vec* result, const Vec* from, const Vec* to, u32 mask, u32 flags, f32 radius) {
    CollisionRecord record;
    if (!data) {
        CopyVector(result, to);
        return false;
    }
    data->Select(to, &record);
    return record.Move(from, to, result, mask, flags, 0, radius);
}
