#ifndef WLP2_TELEVISION_DISPLAY_H
#define WLP2_TELEVISION_DISPLAY_H

#include "game/AgcSprite.h"
#include "game/TextureRenderer.h"

struct RoomKeyTable {
    AgcKey programs[22];
    AgcKey channels[4][2];
    AgcKey backgrounds[3];
};

extern "C" RoomKeyTable televisionFrameKeys;

struct ScreenLayer : AgcSprite {
    ScreenLayer() : AgcSprite(NULL, NULL, 0, 0, 0) {}
};

struct TelevisionDisplay : TextureRenderer {
    static TelevisionDisplay& Instance();
    virtual ~TelevisionDisplay();
    virtual void Render();
    void SetLayer(u32 index, const AgcKey& key);

    Agc graphics;
    ScreenLayer layers[3];
    s32 count;
};

#endif
