#include "game/Camera.h"
#include "game/Directions.h"

Camera::Camera() : Singleton<Camera, &gCamera>(this), active(false) {
#ifdef AWL_HOST
    matrix = NULL;
#endif
    position.x = origin.x;
    position.y = origin.y;
    position.z = origin.z;
    direction.x = unitZ.x;
    direction.y = unitZ.y;
    direction.z = unitZ.z;
    plane = 0.0f;
}

Camera::~Camera() {}

void Camera::SetView(Mtx view) {
    matrix = view;
    Mtx inverse;
    Vec forward = {0.0f, 0.0f, -1.0f};
    Vec target;
    PSMTXInverse(view, inverse);
    PSMTXMultVec(inverse, &origin, &position);
    PSMTXMultVec(inverse, &forward, &target);
    PSVECSubtract(&target, &position, &direction);
    plane = PSVECDotProduct(&position, &direction);
    active = true;
}

void Camera::Reset() {
    active = false;
}

MtxPtr Camera::View() const {
    return matrix;
}

Vec* Camera::Position() {
    return &position;
}

Vec* Camera::Direction() {
    return &direction;
}

f32 Camera::Depth(const Vec* point) const {
    return PSVECDotProduct(point, &direction) - plane;
}
