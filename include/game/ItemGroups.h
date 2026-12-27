#ifndef GAME_ITEM_GROUPS_H
#define GAME_ITEM_GROUPS_H

#include "game/ActorTarget.h"
#include "game/FieldActor.h"

struct ItemGroups;
extern ItemGroups* gItemGroups;

struct GroupRoot {
    GroupList<ItemGroup> all;

    virtual ~GroupRoot() {}
};

struct ItemGroups : Singleton<ItemGroups, &gItemGroups> {
#ifdef AWL_HOST
    ItemGroups() : Singleton<ItemGroups, &gItemGroups>(this) {}
#endif
    GroupRoot root;
    GroupTable<ItemGroup14, 14> byType;
    GroupTable<ItemGroup59, 59> byArea;
};

#endif
