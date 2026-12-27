#include "game/WeatherParticles.h"

ParticleList::ParticleList() {}

ParticleList::~ParticleList() {}

void ParticleList::FinishTransition() {
    Node* tail = &active.tail;
    Node* node = active.head.next;
    while (node != tail) {
        Particle* item = node->value;
        switch (item->phase) {
        case Particle::FadeIn:
            item->phase = Particle::Steady;
            node = node->next;
            break;
        case Particle::FadeOut: {
            Node* expired = node;
            node = node->next;
            Release(expired);
            break;
        }
        default:
            node = node->next;
            break;
        }
    }
}
