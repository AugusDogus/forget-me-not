#ifndef GAME_LINK_MANAGER_H
#define GAME_LINK_MANAGER_H

#include "game/LinkProtocol.h"
#include "game/Task.h"

struct LinkPacket {
    u8* outgoing;
    u8* incoming;
    u8 header[12];
    LinkSource* source;

    LinkPacket(LinkSource*);
    ~LinkPacket();
};

struct LinkManager : Task {
    LinkSource* source;
    LinkPacket* packet;
#ifdef AWL_HOST
    GameLink* link;
    bool finished;
    s32 result = 0;
    s32 rank = 0;
    u8 categories[4] = {};
#else
    LinkInterface* link;
    bool finished;
    s32 result;
    s32 rank;
    s32 field64;
    s32 field68;
#endif

    LinkManager();
    virtual ~LinkManager();
    virtual s32 BeginUpdate(u32 events);
};

#endif
