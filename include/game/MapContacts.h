#ifndef GAME_MAP_CONTACTS_H
#define GAME_MAP_CONTACTS_H

#include "game/List.h"
#include "game/Singleton.h"
#include "dolphin/mtx.h"

struct ContactTarget;

struct MapContact : ListNode<MapContact> {
    MapContact();
    ~MapContact();
    void Remove();
    bool Check(s32 room, const Vec* from, s32 id, const ContactTarget* target);
    bool Attached() const;

    Vec position;
    s32 room;
    s32 id;
};

struct ContactTarget {
    Vec position;
    s32 otherRoom;
    Vec otherPosition;
};

struct MapContacts;
extern MapContacts* gMapContacts;

struct MapContacts : Singleton<MapContacts, &gMapContacts> {
    MapContacts();
    virtual ~MapContacts();
    void Clear();
    bool Check(MapContact* entry, s32 room, const Vec* from, s32 id, const ContactTarget* target);
};

#endif
