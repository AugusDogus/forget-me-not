#include "game/Agc.inl"
#include "game/AgcSprite.h"

AgcSprite::AgcSprite(Agc* data, Textures* tex, u32 root, u32 groupIndex, u8 selected)
    : frame(0), texture(NULL), resource(NULL), group(NULL), animation(NULL) {
    if (data) {
        ConfigureAgcSprite(this, data, tex, root, groupIndex, selected);
    }
}

AgcSprite::~AgcSprite() {}
