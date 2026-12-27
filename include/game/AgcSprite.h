#ifndef GAME_AGC_SPRITE_H
#define GAME_AGC_SPRITE_H

#include "game/Agc.h"

struct AgcSprite {
    AgcSprite(Agc*, GXTexObj*, u32, u32, u8);
    virtual ~AgcSprite();

    u8 frame;
    GXTexObj* texture;
    Agc* resource;
    AgcGroup group;
    AgcAnimation animation;
};

extern "C" void ConfigureAgcSprite(AgcSprite*, Agc*, GXTexObj*, u32, u32, u8);

#endif
