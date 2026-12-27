#include "sdk/particles.h"
#include "sdk/particles_hal.h"

#include <deque>

namespace {
struct Camera {
    HSD_CObj object{};
    HSD_WObj eye{}, interest{};
};

std::deque<Camera> cameras;
HSD_CObj* current{};
} // namespace

extern "C" {
extern HSD_CObj* psCamera;

HSD_CObj* HSD_CObjAlloc() {
    auto& camera = cameras.emplace_back();
    auto& obj = camera.object;
    obj.eyepos = &camera.eye;
    obj.interest = &camera.interest;
    obj.u.up = {0, 1, 0};
    obj.flags = COBJ_UPVEC | COBJ_MTX_DIRTY | COBJ_INVMTX_DIRTY;
    return &obj;
}

void HSD_CObjSetEyePosition(HSD_CObj* camera, Vec* eye) {
    camera->eyepos->pos = *eye;
    camera->flags |= COBJ_MTX_DIRTY | COBJ_INVMTX_DIRTY;
}

void HSD_CObjSetInterest(HSD_CObj* camera, Vec* interest) {
    camera->interest->pos = *interest;
    camera->flags |= COBJ_MTX_DIRTY | COBJ_INVMTX_DIRTY;
}

void HSD_CObjSetUpVector(HSD_CObj* camera, Vec* up) {
    camera->u.up = *up;
    camera->flags |= COBJ_UPVEC | COBJ_MTX_DIRTY | COBJ_INVMTX_DIRTY;
}

void HSD_CObjGetUpVector(HSD_CObj* camera, Vec* up) {
    *up = camera->u.up;
}

void AwlSetParticleView(HSD_CObj* camera, const Mtx view) {
    camera->flags |= COBJ_ROOT | COBJ_INVMTX_DIRTY;
    PSMTXCopy(view, camera->view_mtx);
}

s32 HSD_CObjSetCurrent(HSD_CObj* camera) {
    if (!camera) return FALSE;
    if ((camera->flags & COBJ_MTX_DIRTY) && !(camera->flags & COBJ_ROOT)) {
        C_MTXLookAt(camera->view_mtx, &camera->eyepos->pos, &camera->u.up, &camera->interest->pos);
        camera->flags &= ~COBJ_MTX_DIRTY;
    }
    current = camera;
    return TRUE;
}

HSD_CObj* HSD_CObjGetCurrent() {
    return current;
}

void HSD_CObjGetViewingMtx(HSD_CObj* camera, Mtx out) {
    PSMTXCopy(camera->view_mtx, out);
}

void HSD_CObjEndCurrent() {
    current = nullptr;
}

void psSetBillboardCamera(HSD_CObj* camera) {
    psCamera = camera;
}
}
