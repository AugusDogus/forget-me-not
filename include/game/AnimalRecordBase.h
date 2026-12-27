#ifndef GAME_ANIMAL_RECORD_BASE_H
#define GAME_ANIMAL_RECORD_BASE_H

#include "game/AnimalData.h"
#include "game/MapObject.h"

struct AnimalAction {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;

    void Set(s32 clip, s32 variation, u16 audio) {
        motion = clip;
        mode = variation;
        sound = audio;
    }

    void Set(s32 clip, s32 variation, u16 audio, s32 particle) {
        Set(clip, variation, audio);
        effect = particle;
    }
};

struct AnimalOwner {
    s32 field00;
    s32 id;
    s32 kind;
    s32 group;
};

struct AnimalDisplay {
    u8 field00[0x54];
    u8 animation[0xD0];
};

template <class Data> struct AnimalController {
    u8 field00[0x14];
    AnimalOwner* owner;
    u8 field18[0x18];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    Data* animal;
    s32 state;
    AnimalDisplay* display;
    LinkedMapObject collision;

    s32 CheckPosition(s32 targetRoom, Vec* point);
};

struct LivestockGuide {
    Vec position;
    Vec direction;
    s32 mode;
    u32 elapsed;
    u32 turns;
};

#endif
