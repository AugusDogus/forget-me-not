#ifndef GAME_ROOM_GROUP_H
#define GAME_ROOM_GROUP_H

#include "dolphin/mtx.h"

struct RoomRecord {
    u8 flags;
    s8 group;
};

struct RoomInfo {
    explicit RoomInfo(s32 room);
    virtual ~RoomInfo() {}

    void Set(s32 room);
    u8 IsInterior() const;
    s32 Group() const;

    const RoomRecord* data;
};

struct RoomGroupRecord {
    u32 position;
    u8 direction;
    s8 household;
    u16 count;
    const s16* rooms;
};

enum RoomId { RoomNone = -1, RoomLast = 44 };

struct RoomGroup {
    explicit RoomGroup(s32 id);
    explicit RoomGroup(RoomId room);
    virtual ~RoomGroup() {}

    void Set(s32 id);
    s32 MainRoom() const;
    bool IsMainRoom(s32 room) const;
    u32 RoomCount() const;
    s32 Room(u32 index) const;
    bool Contains(s32 room) const;
    u32 Count() const;
    s32 Member(u32 index) const;
    u8 HasMember(s32 actor) const;
    Vec Position() const;
    Vec Direction() const;
    static s32 Household(s32 id);

    s32 id;
    const RoomGroupRecord* data;
    const s8* actors;
};

#endif
