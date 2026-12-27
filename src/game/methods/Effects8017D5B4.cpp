#include "game/MotionSequence.h"

extern "C" {
void ReleaseActorModel(ActorModel**);
void UnlinkActorModelPlayback(ActorModel*);

void ReleaseMotionModels(MotionSequence* self) {
    if (self->model) {
        UnlinkActorModelPlayback(self->model);
        self->model = NULL;
    }
    if (self->child) {
        ReleaseActorModel(&self->child);
        self->child = NULL;
    }
}
}
