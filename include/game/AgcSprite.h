#ifndef GAME_AGC_SPRITE_H
#define GAME_AGC_SPRITE_H

#include "game/Agc.h"

struct AgcSprite {
#ifdef AWL_HOST
    typedef TexturePalette Textures;
    enum { Animated = 1 };
#else
    typedef GXTexObj Textures;
#endif
    AgcSprite(Agc*, Textures*, u32, u32, u8);
    virtual ~AgcSprite();

    u8 frame;
    Textures* texture;
    Agc* resource;
    AgcGroup group;
    AgcAnimation animation;
};

extern "C" void ConfigureAgcSprite(AgcSprite*, Agc*, AgcSprite::Textures*, u32, u32, u8);

#endif
