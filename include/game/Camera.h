#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H

#include "dolphin/mtx.h"
#include "game/Singleton.h"

struct Camera;
extern Camera* gCamera;

struct Camera : Singleton<Camera, &gCamera> {
    Camera();
    virtual ~Camera();
    void SetView(Mtx view);
    void Reset();
    MtxPtr View() const;
    Vec* Position();
    Vec* Direction();
    f32 Depth(const Vec* point) const;

    bool active;
    MtxPtr matrix;
    Vec position;
    Vec direction;
    f32 plane;
};

#endif
