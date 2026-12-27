#include "game/Field.h"

extern "C" {
void StartEventActorPathAtScaledSpeed(void*, f32);

void StartEventActorAtNormalSpeed(void* actor) {
    StartEventActorPathAtScaledSpeed(actor, 1.0f);
}
}
