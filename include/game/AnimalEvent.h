#ifndef GAME_ANIMAL_EVENT_H
#define GAME_ANIMAL_EVENT_H

#include "dolphin/mtx.h"

struct AnimalEvent {
    s32 sender;
    s32 code;
    void* data;
    s32 item;
    s32 target;
    s32 type;
    s32 area;
    s32 room;
    Vec position;
    f32 radius;

    AnimalEvent(s32 source, s32 kind, void* payload, s32 id, s32 roomId, const Vec& point, f32 range)
        : sender(source), code(kind), data(payload), item(0), target(id), type(-1), area(-1),
          room(roomId), position(point), radius(range) {}

    virtual ~AnimalEvent() {}
};

struct AnimalOwner {
    virtual ~AnimalOwner();
    s32 id;
    s32 type;
    s32 area;
};

extern "C" s32 SendActorMessage(AnimalEvent*);

#endif
