#ifndef GAME_GRASS_RECORD_H
#define GAME_GRASS_RECORD_H

#include "game/SaveRecord.h"
#include "dolphin/types.h"

struct GrassRecord : SaveRecord {
    GrassRecord();
    virtual ~GrassRecord();
    virtual void Transfer(void*);
    u16 growth;
    u8 variant;
};

#endif
