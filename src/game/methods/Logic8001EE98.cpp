#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapResources.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/RuntimeState.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
double atan2(double y, double x);
u8 IsPlacementBlockedByBarnStall(MapWorld*, s32 room, const Vec* point);
}
extern s32 groundKind;

#include "game/MapObject.inl"

static inline Vec PlayerPosition() {
#ifdef AWL_HOST
    return gRuntimeState->start;
#else
    return Field<Vec>(gRuntimeState, 0x3C0);
#endif
}

static inline Vec ActorPosition() {
#ifdef AWL_HOST
    return gRuntimeState->field3FC->pose.position;
#else
    return Field<Vec>(Field<void*>(gRuntimeState, 0x3FC), 0x100);
#endif
}

static inline bool InPlacementArea(s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (point->x < 178.0f || 207.0f < point->x) {
        return false;
    }
    if (point->z < 128.0f || 150.5f < point->z) {
        return false;
    }
    return true;
}

static inline s32 CameraRegion(s32 room, const Vec* point) {
    if (room != 1) {
        return -1;
    }
    if (171.0f <= point->x && point->x <= 180.0f && 111.0f <= point->z && point->z <= 118.0f) {
        return 0;
    }
    if (192.0f <= point->x && point->x <= 199.0f && 111.0f <= point->z && point->z <= 120.0f) {
        return 1;
    }
    if (216.0f <= point->x && point->x <= 229.0f && 112.0f <= point->z && point->z <= 130.0f) {
        return 2;
    }
    return -1;
}

extern "C" u8 FindNearbyMapPlacement(MapWorld* world, Vec* result, s32 room, Vec position, u8 step, s32 kind,
                          s32 mode, s32 index, Vec heading, f32 minRadius, f32 maxRadius,
                          f32 increment) {
    MapObject probe;
    MapObject behind;
    Mtx rotation;
    Vec candidate, direction, facing;
    Vec base = position;
    s32 angle = 0;
    u8 found = 0;
    f32 radius = minRadius;

    switch (kind) {
    case 0:
        probe.ConfigureDefault();
        break;
    case 1:
        probe.ConfigureById(index);
        break;
    case 2:
        probe.ConfigureBySlot(index);
        break;
    case 3:
        probe.ConfigureSmall(index);
        break;
    case 4:
        probe.ConfigureLarge();
        break;
    case 5:
        probe.ConfigureFixed();
        break;
    }
    behind.ConfigureDefault();
    behind.kind = room;
    behind.transformed = false;
    CopyVector(&behind.heading, &unitZ);
    behind.enabled = 1;
    probe.kind = room;
    probe.transformed = false;
    CopyVector(&probe.heading, &unitZ);
    probe.enabled = 1;

    if (mode == 2 || mode == 3) {
        const Vec& target = mode == 3 ? PlayerPosition() : ActorPosition();
        CopyVector(&facing, &target);
        facing.y = 0.0f;
        PSVECSubtract(&facing, &base, &facing);
        if (0.0f != facing.x || 0.0f != facing.z) {
            PSVECNormalize(&facing, &facing);
        }
        angle = 57.29578f * static_cast<f32>(atan2(facing.x, facing.z));
        while (angle < 0) {
            angle += 360;
        }
        while (angle >= 360) {
            angle -= 360;
        }
    }

    while (radius <= maxRadius) {
        for (; angle < 360U; angle += step) {
            PSMTXRotRad(rotation, 'y', 0.017453292f * static_cast<u32>(angle));
            PSMTXMultVec(rotation, &heading, &direction);
            probe.transformed = false;
            CopyVector(&probe.heading, &direction);
            PSVECScale(&direction, &direction, radius);
            PSVECAdd(&base, &direction, &candidate);
            probe.transformed = false;
            CopyVector(&probe.position, &candidate);
            if (probe.CheckPosition()) {
                continue;
            }
            if (mode == 0) {
                if (IsPlacementBlockedByBarnStall(world, room, &candidate) == 1) {
                    continue;
                }
            } else if (mode == 1) {
                if (!InPlacementArea(room, &candidate)) {
                    continue;
                }
            } else if (mode == 4) {
                if (room == 7) {
                    if (IsPlacementBlockedByBarnStall(world, room, &candidate) == 1) {
                        continue;
                    }
                } else if (room == 1) {
                    if (!InPlacementArea(room, &candidate)) {
                        continue;
                    }
                }
                Vec offset;
                PSVECScale(&probe.heading, &offset, 1.5f);
                PSVECSubtract(&candidate, &offset, &offset);
                behind.transformed = false;
                CopyVector(&behind.position, &offset);
                if (behind.CheckPosition()) {
                    continue;
                }
            } else if (mode == 2 || mode == 3) {
                if (CameraRegion(room, &candidate) != -1) {
                    continue;
                }
                if (!gMapResources->Data(groundKind)
                         ->Contains(&candidate, CollisionRecord::AllSurfaces)) {
                    continue;
                }
                candidate.y = gMapResources->Data(groundKind)->Height(&candidate);
            }
            found = 1;
            break;
        }
        if (found) {
            break;
        }
        radius += increment;
        angle = 0;
    }
    if (!found) {
        CopyVector(&candidate, &origin);
    }
    CopyVector(result, &candidate);
    return found;
}
