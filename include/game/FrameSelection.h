#ifndef GAME_FRAME_SELECTION_H
#define GAME_FRAME_SELECTION_H

#include "game/Agc.h"

// Selection tables use three byte indices per frame and word alignment.
template <u32 Count> union AgcKeys {
    AgcKey entries[Count];
    u32 alignment;
};

struct AgcFrameSlot {
    u32 field00;
    Agc* resource;
    u8 field08[0x2C];
    AgcFrameData* frame;

    void Select(const AgcKey& key) {
        frame = resource->Frame(key.root, key.group, key.frame);
    }
};

#endif
