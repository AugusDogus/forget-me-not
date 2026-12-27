#include "game/WeatherParticles.h"

CloudTask::~CloudTask() {
    cloudPool.Clear();
}

ParticleNode::~ParticleNode() {}
