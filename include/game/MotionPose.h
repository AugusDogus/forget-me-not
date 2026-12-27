#ifndef GAME_MOTION_POSE_H
#define GAME_MOTION_POSE_H

#include "game/Directions.h"
#include "game/VectorMath.h"

struct MapObjectBase;

struct MotionPose {
    s32 room;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec targetDirection;
    f32 speed;
    bool arrived;
    bool aligned;
    MapObjectBase* collider;
    s32 heading;
    s32 targetHeading;
    s32 tracking;
    s32 trackedId;

    MotionPose()
        : room(1), position(origin), direction(unitZ), targetRoom(1), target(origin),
          targetDirection(unitZ), speed(0.1f), arrived(true), aligned(true), collider(NULL),
          heading(0), targetHeading(0), trackedId(-1) {}

    ~MotionPose();

    void SetTargetDirection(Vec dir);
    void SetDirection(Vec dir);

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }

    void SetPosition(Vec value) {
        CopyVector(&position, &value);
    }
};

#endif
