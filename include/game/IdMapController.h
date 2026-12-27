#ifndef GAME_ID_MAP_CONTROLLER_H
#define GAME_ID_MAP_CONTROLLER_H

#include "game/IdMap.h"
#ifdef AWL_HOST
#include "dolphin/mtx.h"
#endif

struct IdRecord {
    s32 map;
    u32 key;

    IdRecord();
    IdRecord(s32 map, u32 key) : map(map), key(key) {}
    virtual ~IdRecord() {}
    bool operator==(const IdRecord& other) const {
        return map == other.map && key == other.key;
    }
};

struct IdHistory {
    u32 field00;
    enum { Capacity = 36 };
    IdRecord records[Capacity];

    u32 Add(s32 map, u32 key);
    void Remove(u32 index);
    void Clear();
    bool Contains(s32 map, u32 key) const;
};

struct PathNode {
    f32 x;
    f32 z;
#ifdef AWL_HOST
    u32 id, count, links;

    Vec Position() const {
        Vec point = {x, 0.0f, z};
        return point;
    }
#else
    u8 data[12];
#endif
};

struct IdResource {
    u32 field00;
    u32 nodeCount;
    u32 field08;
    u32 count;
    u32 nodeOffset;
    u32 field14;
    u32 offset;
};

struct IdCandidates {
    virtual ~IdCandidates() {}
    u32 count;
    u32 keys[32];

    IdCandidates() : count(0) {}
    const u32& At(u32 i) const { return keys[i]; }
    void Reset();
    void Append(const u32& key);
};

struct IdMapController {
    u8 field00[4];
    const IdResource* resource;
    s32 map;

    const IdResource* Info() const;
    const PathNode* NodeAt(u32 offset) const;
    const IdPair* PairAt(u32 offset) const;
    s32 Select(s32 id, const IdHistory* history) const;
    s32 ValueForKey(s32 key) const;
    s32 KeyForValue(s32 value) const;
    s32 MakeKey(u32 group, u32 index, const IdHistory* history) const;
    s32 RandomKey(u32 group, const IdHistory* history) const;

#define ID_HANDLERS(index)                                                  \
    s32 Select##index(s32 id, const IdHistory* history) const;               \
    s32 ValueForKey##index(s32 key) const;                                   \
    s32 KeyForValue##index(s32 value) const

    ID_HANDLERS(0);
    ID_HANDLERS(1);
    ID_HANDLERS(2);
    ID_HANDLERS(3);
    ID_HANDLERS(4);
    ID_HANDLERS(5);
    ID_HANDLERS(6);
    ID_HANDLERS(7);
    ID_HANDLERS(8);
    ID_HANDLERS(9);
    ID_HANDLERS(10);
    ID_HANDLERS(11);
    ID_HANDLERS(12);
    ID_HANDLERS(13);
    ID_HANDLERS(14);
    ID_HANDLERS(15);
    ID_HANDLERS(16);
    ID_HANDLERS(17);
    ID_HANDLERS(18);
    ID_HANDLERS(19);
    ID_HANDLERS(20);
    ID_HANDLERS(21);
    ID_HANDLERS(22);
    ID_HANDLERS(23);
    ID_HANDLERS(24);
    ID_HANDLERS(25);
    ID_HANDLERS(26);
    ID_HANDLERS(27);
    ID_HANDLERS(28);
    ID_HANDLERS(29);
    ID_HANDLERS(30);
    ID_HANDLERS(31);
    ID_HANDLERS(32);
    ID_HANDLERS(33);
    ID_HANDLERS(34);
    ID_HANDLERS(35);
    ID_HANDLERS(36);
    ID_HANDLERS(37);
    ID_HANDLERS(38);
    ID_HANDLERS(39);
    ID_HANDLERS(40);
    ID_HANDLERS(41);
    ID_HANDLERS(42);
    ID_HANDLERS(43);
    ID_HANDLERS(44);
    ID_HANDLERS(45);
    ID_HANDLERS(46);
    ID_HANDLERS(47);
    ID_HANDLERS(48);
    ID_HANDLERS(49);
    ID_HANDLERS(50);
    ID_HANDLERS(51);
    ID_HANDLERS(52);
    ID_HANDLERS(53);
    ID_HANDLERS(54);
    ID_HANDLERS(55);

#undef ID_HANDLERS
};

#ifdef AWL_HOST
struct RouteStart {
    virtual ~RouteStart() {}

    const IdMapController* controller;
    u32 index;
    u32 best;
    s32 room;
    Vec start;
    f32 distance;
    bool reachable;

    RouteStart(const IdMapController*, const Vec&);
};

#endif

#endif
