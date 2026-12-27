#ifndef GAME_ANIMAL_ACTORS_H
#define GAME_ANIMAL_ACTORS_H

#include "dolphin/types.h"
#include "game/Singleton.h"

struct AnimalActorLink {
    s32 actor;
    s32 animal;
};

struct AnimalActors;
extern "C" AnimalActors* gAnimalActors;

struct AnimalActors : Singleton<AnimalActors, &gAnimalActors> {
    AnimalActors();
#ifdef AWL_HOST
    ~AnimalActors();
#endif
    AnimalActorLink birds[8];
    AnimalActorLink livestock[8];

    s32 FindActor(s32 animal) {
        enum { SlotsPerGroup = sizeof(birds) / sizeof(birds[0]) };
        AnimalActorLink* link = birds;
        for (s32 i = 0; i < SlotsPerGroup; ++i, ++link) {
            if (link->animal == animal) {
                return link->actor;
            }
        }
        link = livestock;
        for (s32 i = 0; i < SlotsPerGroup; ++i, ++link) {
            if (link->animal == animal) {
                return link->actor;
            }
        }
        return 0;
    }
};

#endif
