#ifndef GAME_WEATHER_POOL_INIT_H
#define GAME_WEATHER_POOL_INIT_H

#include "game/WeatherParticles.h"

template <> inline void ListNode<Particle>::Detach() {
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

template <> inline void ListNode<Particle>::InsertAfter(ListNode* node) {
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

template <> inline void IntrusiveList<Particle>::ClearLinks() {
    Link* end = &tail;
    Link* item = head.next;
    while (item != end) {
        item->Detach();
        item = head.next;
    }
}

#endif
