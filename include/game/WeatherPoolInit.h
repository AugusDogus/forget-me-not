#ifndef GAME_WEATHER_POOL_INIT_H
#define GAME_WEATHER_POOL_INIT_H

#include "game/WeatherParticles.h"

#ifdef AWL_HOST
// Other weather units import these specializations by name even at -O2.
#define WEATHER_POOL_INLINE inline __attribute__((used))
#else
#define WEATHER_POOL_INLINE inline
#endif

template <> WEATHER_POOL_INLINE void ListNode<Particle>::Detach() {
    ListNode* left = prev;
    ListNode* right = next;
    if (left) {
        left->next = right;
    }
    if (right) {
        right->prev = left;
    }
    prev = NULL;
    next = NULL;
    owner = NULL;
}

template <> WEATHER_POOL_INLINE void ListNode<Particle>::InsertAfter(ListNode* node) {
    if (owner) {
        Detach();
    }
    ListNode* right = node->next;
    node->next = this;
    if (right) {
        right->prev = this;
    }
    prev = node;
    next = right;
    owner = node->owner;
}

template <> WEATHER_POOL_INLINE void IntrusiveList<Particle>::ClearLinks() {
    Link* end = &tail;
    Link* item = head.next;
    while (item != end) {
        item->Detach();
        item = head.next;
    }
}

#undef WEATHER_POOL_INLINE

#endif
