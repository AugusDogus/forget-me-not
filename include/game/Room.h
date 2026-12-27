#ifndef GAME_ROOM_H
#define GAME_ROOM_H

#include "dolphin/mtx.h"

struct RoomPlacement {
    s32 kind;
    s32 id;
    s32 parameter;
    Vec position;
    Vec direction;
    f32 field24;
    f32 field28;
};

struct MapChangeRecord {
    s32 link;
    s32 room;
    Vec position;
    Vec direction;
    s32 index;
    s32 type;
    u8 flags;
    s32 actors[2];
    s32 message;
    s32 alternate;
};

extern MapChangeRecord mapChangeRecords[107];
extern const RoomPlacement* roomPlacements[82];

struct MapChangePoint {
    explicit MapChangePoint(s32 index);
    s32 ObjectId() const;
    s32 Room() const;
    s32 Group() const;
    bool Check(s32 actor, s32* message, s32* speaker) const;
    bool MayEnter(s32 actor) const;
    bool MainRoom() const;
    bool Available(s32 actor) const;
    bool GroupPresent(s32 actor) const;
    bool GroupAvailable(s32 actor) const;
    bool ActorPresent(s32 actor) const;
    void Message(s32* message, s32* speaker) const;
    void Alternate(s32* message, s32* speaker) const;

    const MapChangeRecord* record;
    s32 index;
};

#endif
