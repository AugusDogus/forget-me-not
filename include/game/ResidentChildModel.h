#ifndef GAME_RESIDENT_CHILD_MODEL_H
#define GAME_RESIDENT_CHILD_MODEL_H

#include "game/ActorModel.h"

// Capacity for a rigid child with six nodes. CreateModel packs the texture
// overrides directly after the nodes used by each skeleton.
struct ResidentChildModelStorage {
    ActorModel model;
    Playback playback;
    ModelNode nodes[6];
    TextureOverride overrides[ActorModel::Slots];
};

extern "C" ResidentChildModelStorage residentChildModels[40];

#endif
