#include "game/WeatherParticles.h"

extern "C" {
void OSReport(const char*, ...);
s32 SetWeatherParticlePhase(ParticleList*, Particle*, s32, u8, f32);
}

static inline void AddParticles(ParticleList* self, u32 delta) {
    for (u32 i = 0; i < delta; ++i) {
        self->Create(Particle::Steady, 1.0f);
    }
}

static inline void RemoveParticles(ParticleList* self, u32 delta, ParticleList::Node* tail) {
    for (u32 i = 0; i < delta; ++i) {
        ParticleList::Node* first = self->active.head.next;
        if (first == tail) {
            OSReport("can't delete no longer\n");
            break;
        }
        self->Release(first);
    }
}

static inline void FadeOutParticles(ParticleList* self, ParticleList::Node*& node, u32 delta,
                                    ParticleList::Node* tail, f32 offset, s32 duration) {
    u32 i = 0;
    for (; node != tail; node = node->next) {
        SetWeatherParticlePhase(self, node->value, duration, Particle::FadeOut, offset);
        if (++i >= delta) {
            break;
        }
    }
}

void ParticleList::SetCounts(u32 start, u32 end, f32 offset, s32 duration) {
    u32 count = 0;
    ParticleList::Node* tail = &active.tail;
    for (ParticleList::Node* node = active.head.next; node != tail; node = node->next) {
        ++count;
    }
    if (start > count) {
        AddParticles(this, start - count);
    } else if (start < count) {
        RemoveParticles(this, count - start, tail);
    }

    ParticleList::Node* current;
    if (static_cast<s32>(end) > static_cast<s32>(start)) {
        for (u32 i = start + 1; i <= end; ++i) {
            Create(Particle::FadeIn, offset);
        }
    } else if (static_cast<s32>(end) < static_cast<s32>(start)) {
        current = active.head.next;
        FadeOutParticles(this, current, start - end, tail, offset, duration);
    }
}
