#include "game/OrbitCamera.h"

struct EventScene;
struct EventActor;

extern "C" {
bool IsEventActorInInitState(const void*);
EventActor* FindEventSceneActor(EventScene*, s32);
void BuildAxisRotationMatrix(Mtx, char, f32);

void BuildOrbitCameraRotation(OrbitCamera& camera, Mtx rotation) {
    Mtx pitch, yaw;
    BuildAxisRotationMatrix(pitch, 'x', camera.rotation.x);
    BuildAxisRotationMatrix(yaw, 'y', camera.rotation.y);
    PSMTXConcat(yaw, pitch, rotation);
}

bool IsEventActorVisible(EventScene* scene, s32 id) {
    EventActor* actor = FindEventSceneActor(scene, id);
    if (actor == NULL) {
        return false;
    }
    return !IsEventActorInInitState(actor);
}
}
