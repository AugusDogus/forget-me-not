#ifndef GAME_FIELD_VIEW_H
#define GAME_FIELD_VIEW_H

#include "game/Task.h"
#ifdef AWL_HOST
#include "game/OrbitCamera.h"
#include "game/states/GuideStates.h"
#endif

struct ViewSnapshot {
    Vec position;
    Vec target;
    Vec rotation;
    Vec orbit;
    f32 distance;

    Vec Rotation(f32 yaw) const {
        Vec value = {rotation.x, yaw, rotation.z};
        return value;
    }
};

struct FieldView;
extern FieldView* gFieldView;

struct FieldView : OrbitView, Task, Singleton<FieldView, &gFieldView>
#ifdef AWL_HOST
                 , GuideStates
#endif
{
    FieldView();
    virtual ~FieldView();
    s32 BeginUpdate(u32 events);

    s32 Tick(u32 events) {
        return 0;
    }

    s32 EndUpdate(u32 events) {
        return 0;
    }

    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);

    s32 state;
    u32 yawTimer;
    f32 targetYaw;
    f32 startYaw;
    u8 data114[8];
    Vec from;
    Vec to;
    s32 timer;
    s32 duration;
    ViewSnapshot snapshot;
    bool saved;
    Vec normal;
    f32 pointPlane;
    f32 cameraPlane;
    bool inFront;
};

#endif
