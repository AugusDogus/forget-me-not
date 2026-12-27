#include "game/Room.h"
#include "game/RoomGroup.h"
#include "game/RoomActors.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/PackedArray.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

MapChangePoint::MapChangePoint(s32 index) : record(&mapChangeRecords[index]), index(index) {}

s32 MapChangePoint::ObjectId() const {
    return index + 82;
}

s32 MapChangePoint::Room() const {
    s32 room = record->room;
    switch (room) {
    case 37:
    case 38:
        if (gClock->Chapter() == 0) {
            return 37;
        }
        room = 38;
        break;
    }
    return room;
}

s32 MapChangePoint::Group() const {
    return RoomInfo(Room()).Group();
}

bool MapChangePoint::Check(s32 actor, s32* message, s32* speaker) const {
    s32 text;
    s32 person;
#ifdef AWL_HOST
    if ((actor == 0 || actor == -1) && index == 13 && gSaveGame->player.carried == 2) {
#else
    if ((actor == 0 || actor == -1) && index == 13 && Field<s32>(gSaveGame, 0x11CC8) == 2) {
#endif
        text = 188;
        person = 1;
    } else if (!Available(actor)) {
        Alternate(&text, &person);
    } else if (!MayEnter(actor)) {
        Message(&text, &person);
    } else {
        return true;
    }

    switch (text) {
    case 0:
        return true;
    case 182:
    case 183:
        person = 9;
        break;
    }
    if (message) {
        *message = text;
    }
    if (speaker) {
        *speaker = person;
    }
    return false;
}

bool MapChangePoint::MayEnter(s32 actor) const {
    if (Room() == -1) {
        return false;
    }
    if (record->type == 3) {
        return true;
    }
    switch (index) {
    case 91:
        return true;
    case 101:
        if (gClock->Chapter() != 0) {
#ifdef AWL_HOST
            u8 set = gSaveGame->eventFlags.completed.Test(0x170);
#else
            u8 set = Field<PackedArray>(gSaveGame, 0x120A4).Get(0x170) != 0;
#endif
            if (!set) {
                return true;
            }
        }
        break;
    case 22:
        return false;
    }
    bool mainRoom = !RoomInfo(MapChangePoint(record->link).Room()).IsInterior() &&
                    RoomGroup(Group()).IsMainRoom(Room()) != 0;
    if (mainRoom) {
        if (GroupPresent(actor)) {
            return true;
        }
    } else if (ActorPresent(actor)) {
        return true;
    }
    return false;
}

inline bool MapChangePoint::MainRoom() const {
    bool mainRoom = !RoomInfo(MapChangePoint(record->link).Room()).IsInterior() &&
                    RoomGroup(Group()).IsMainRoom(Room()) != 0;
    return mainRoom;
}

bool MapChangePoint::Available(s32 actor) const {
    RoomGroup group(Group());
    RoomActors* actors = roomActors;
    if (Room() == -1) {
        return false;
    }
    if (group.HasMember(actor)) {
        return true;
    }
    switch (index) {
    case 12:
        if (actors->Blocked(10)) {
            return false;
        }
        break;
    case 11:
        if (gClock->Chapter() != 0 && actors->Blocked(31)) {
            return false;
        }
        break;
    }
    if (MainRoom() && !GroupAvailable(actor)) {
        return false;
    }
    for (u32 i = 0; i < 2; ++i) {
        if (group.HasMember(record->actors[i]) && actors->Blocked(record->actors[i])) {
            return false;
        }
    }
    return true;
}

bool MapChangePoint::GroupPresent(s32 actor) const {
    s32 id = Group();
    RoomGroup group(id);
    if (group.HasMember(actor)) {
        return true;
    }
    u32 count = group.Count();
    if (!count) {
        return true;
    }
#ifdef AWL_HOST
    if (id == 1 && actor == gSaveGame->spouse) {
#else
    void* data = gSaveGame;
    if (id == 1 && actor == Field<s32>(data, 0x27E54)) {
#endif
        return true;
    }
    RoomActors* actors = roomActors;
    for (u32 i = 0; i < count; ++i) {
        if (actors->InGroup(group.Member(i), group.id)) {
            return true;
        }
    }
    return false;
}

bool MapChangePoint::GroupAvailable(s32 actor) const {
    s32 id = Group();
    RoomGroup group(id);
    if (group.HasMember(actor)) {
        return true;
    }
    u32 count = group.Count();
    if (!count) {
        return true;
    }
#ifdef AWL_HOST
    if (id == 1 && actor == gSaveGame->spouse) {
#else
    void* data = gSaveGame;
    if (id == 1 && actor == Field<s32>(data, 0x27E54)) {
#endif
        return true;
    }
    RoomActors* actors = roomActors;
    s32 member;
    bool available = true;
    for (u32 i = 0; i < count; ++i) {
        member = group.Member(i);
        if (!actors->Blocked(member)) {
            if (actors->InGroup(member, id)) {
                return true;
            }
        } else {
            available = false;
        }
    }
    return available;
}

bool MapChangePoint::ActorPresent(s32 actor) const {
    s32 group = Group();
    s32 room = Room();
#ifndef AWL_HOST
    void* data = gSaveGame;
#endif
    bool resident = RoomGroup(Group()).HasMember(actor) != 0;
    if (resident) {
        return true;
    }
#ifdef AWL_HOST
    if (group == 1 && actor == gSaveGame->spouse) {
#else
    if (group == 1 && actor == Field<s32>(data, 0x27E54)) {
#endif
        return true;
    }

    RoomActors* actors = roomActors;
    s32 count = 0;
    for (u32 i = 0; i < 2; ++i) {
        s32 member = record->actors[i];
        if (member != -1) {
            ++count;
            if (actors->InRoom(member, room)) {
                return true;
            }
        }
    }
    return static_cast<u8>(count == 0);
}

void MapChangePoint::Message(s32* message, s32* speaker) const {
    if (message) {
        *message = record->message;
    }
    if (speaker) {
        *speaker = -1;
    }
}

void MapChangePoint::Alternate(s32* message, s32* speaker) const {
    s32 text;
    s32 person;
    if (record->type == 3 || index == 91) {
#ifndef AWL_HOST
        void* data = gSaveGame;
#endif
        RoomGroup group(Group());
        s32 room = group.MainRoom();
        for (u32 i = 0; i < 2; ++i) {
            s32 member = group.Member(i);
#ifdef AWL_HOST
            if (member != -1 && room == gSaveGame->rooms[member]) {
#else
            if (member != -1 && room == static_cast<s32*>(data)[member + 0xA8A4]) {
#endif
                break;
            }
        }
        // The original always uses the first resident, even if the loop found another.
        person = group.Member(0);
        text = record->message;
    } else {
        text = record->alternate;
        person = -1;
    }
    if (message) {
        *message = text;
    }
    if (speaker) {
        *speaker = person;
    }
}

Vec changeNorth = axisNorth;
Vec changeSouth = axisSouth;
Vec changeWest = axisWest;
Vec changeEast = axisEast;

MapChangeRecord mapChangeRecords[] = {
    {28, 3, {-2.0f, 0.0f, -0.8f}, changeNorth, 0, 1, 0x01, {-1, -1}, 0, 0},
    {44, 9, {0.0f, 0.0f, -1.0f}, changeNorth, 1, 1, 0x09, {-1, -1}, 0, 0},
    {46, 7, {0.0f, 0.0f, -20.7f}, changeSouth, 2, 1, 0x01, {-1, -1}, 0, 0},
    {45, 7, {0.0f, 0.0f, -1.0f}, changeNorth, 3, 1, 0x01, {-1, -1}, 0, 0},
    {39, 13, {-2.0f, 0.0f, -1.0f}, changeNorth, 7, 1, 0x03, {7, -1}, 0, 168},
    {-1, -1, {0.0f, 0.0f, -1.0f}, changeNorth, 4, 1, 0x01, {-1, -1}, 169, 169},
    {49, 8, {3.4f, 0.0f, -1.0f}, changeNorth, 9, 1, 0x01, {-1, -1}, 0, 0},
    {51, 12, {0.0f, 0.0f, -1.0f}, changeNorth, 5, 1, 0x01, {-1, -1}, 0, 0},
    {61, 17, {0.0f, 0.0f, -1.0f}, changeNorth, 18, 1, 0x03, {20, -1}, 170, 168},
    {53, 33, {-3.0f, 0.0f, -1.0f}, changeNorth, 12, 1, 0x03, {11, 12}, 170, 168},
    {56, 35, {-0.8f, 0.0f, -1.0f}, changeNorth, 11, 1, 0x03, {14, 15}, 170, 168},
    {59, 37, {2.0f, 0.0f, -1.0f}, changeNorth, 10, 1, 0x03, {17, 18}, 170, 168},
    {69, 31, {0.0f, 0.0f, -1.0f}, changeNorth, 13, 1, 0x03, {-1, -1}, 170, 168},
    {81, 14, {0.0f, 0.0f, -1.2f}, changeNorth, -1, 0, 0x02, {22, 23}, 171, 172},
    {82, 15, {1.6f, 0.0f, -2.2f}, changeWest, 14, 1, 0x03, {21, -1}, 170, 168},
    {83, 16, {0.0f, 0.0f, -1.0f}, changeNorth, 15, 1, 0x03, {19, -1}, 170, 168},
    {84, 18, {-1.9f, 0.0f, -1.0f}, changeNorth, 16, 1, 0x01, {-1, -1}, 173, 174},
    {88, 26, {0.0f, 0.0f, -1.0f}, changeNorth, 19, 1, 0x03, {17, -1}, 170, 168},
    {89, 42, {0.0f, 0.0f, -1.0f}, changeNorth, 20, 1, 0x03, {-1, -1}, 0, 0},
    {90, 43, {0.0f, 0.0f, -1.0f}, changeNorth, 22, 1, 0x03, {29, 30}, 170, 168},
    {93, 20, {0.0f, 0.0f, -1.0f}, changeNorth, 17, 1, 0x01, {-1, -1}, 0, 0},
    {104, 39, {0.0f, 0.0f, 0.6f}, changeNorth, -1, 0, 0x03, {6, 28}, 170, 168},
    {105, 41, {0.0f, 0.0f, -1.0f}, changeNorth, 21, 1, 0x01, {-1, -1}, 179, 179},
    {40, 10, {0.0f, 0.0f, -1.0f}, changeNorth, 6, 1, 0x01, {-1, -1}, 0, 0},
    {42, 11, {0.0f, 0.0f, -1.0f}, changeNorth, 8, 1, 0x01, {-1, -1}, 0, 0},
    {106, 40, {-4.2f, 0.0f, -3.4f}, changeEast, -1, 3, 0x01, {-1, -1}, 0, 0},
    {-1, -1, {0.0f, 0.0f, 0.0f}, changeNorth, -1, 0, 0x00, {-1, -1}, 175, 175},
    {-1, -1, {0.0f, 0.0f, 0.0f}, changeNorth, -1, 0, 0x00, {-1, -1}, 175, 175},
    {0, 1, {168.0f, 0.0f, 121.0f}, axisSouth, -1, 0, 0x05, {-1, -1}, 0, 0},
    {31, 4, {2.6f, 0.0f, -0.5f}, changeNorth, 5, 2, 0x05, {-1, -1}, 0, 0},
    {35, 5, {3.1f, 0.0f, -2.2f}, changeWest, 6, 2, 0x05, {-1, -1}, 0, 0},
    {29, 3, {2.6f, 0.0f, -7.1f}, changeSouth, -1, 0, 0x05, {-1, -1}, 0, 0},
    {37, 6, {3.5f, 0.0f, -4.7f}, changeWest, 11, 1, 0x05, {-1, -1}, 0, 0},
    {-1, -1, {0.0f, 0.0f, 0.0f}, changeNorth, 9, 2, 0x00, {-1, -1}, 0, 0},
    {-1, -1, {0.0f, 0.0f, 0.0f}, changeNorth, 10, 2, 0x00, {-1, -1}, 0, 0},
    {30, 3, {-3.2f, 0.0f, -2.2f}, changeEast, 34, 1, 0x05, {-1, -1}, 0, 0},
    {38, 6, {2.0f, 0.0f, -0.5f}, changeNorth, 35, 2, 0x05, {-1, -1}, 0, 0},
    {32, 4, {-3.3f, 0.0f, -4.6f}, axisEast, 43, 2, 0x05, {-1, -1}, 0, 0},
    {36, 5, {1.8f, 0.0f, -7.2f}, axisSouth, -1, 0, 0x05, {-1, -1}, 0, 0},
    {4, 1, {168.0f, 0.0f, 145.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {23, 1, {166.3f, 0.0f, 133.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {43, 11, {2.6f, 0.0f, -1.5f}, axisWest, 142, 2, 0x01, {-1, -1}, 0, 0},
    {24, 1, {165.5f, 0.0f, 137.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {41, 10, {-2.7f, 0.0f, -1.9f}, axisEast, 153, 1, 0x01, {-1, -1}, 0, 0},
    {1, 1, {184.0f, 0.0f, 119.0f}, axisSouth, -1, 0, 0x09, {-1, -1}, 0, 0},
    {3, 1, {179.5f, 0.0f, 135.5f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {2, 1, {170.0f, 0.0f, 135.0f}, axisWest, 115, 2, 0x01, {-1, -1}, 0, 0},
    {52, 12, {1.5f, 0.0f, -2.5f}, axisWest, 114, 2, 0x01, {-1, -1}, 0, 0},
    {50, 8, {-3.3f, 0.0f, -0.1f}, axisNorth, 116, 1, 0x01, {-1, -1}, 0, 0},
    {6, 1, {179.5f, 0.0f, 133.5f}, axisSouth, -1, 0, 0x01, {-1, -1}, 0, 0},
    {48, 7, {7.1f, 0.0f, -5.3f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {7, 1, {170.0f, 0.0f, 130.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {47, 7, {6.8f, 0.0f, -15.0f}, axisWest, 159, 1, 0x01, {-1, -1}, 0, 0},
    {9, 1, {152.0f, 0.0f, 65.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {55, 34, {3.7f, 0.0f, -6.1f}, axisNorth, -1, 3, 0x01, {13, -1}, 181, 186},
    {54, 33, {4.4f, 0.0f, -1.0f}, axisSouth, -1, 3, 0x01, {-1, -1}, 0, 0},
    {10, 1, {152.0f, 0.0f, 74.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {58, 36, {3.2f, 0.0f, -6.5f}, axisNorth, -1, 3, 0x01, {16, -1}, 185, 180},
    {57, 35, {3.0f, 0.0f, -0.3f}, axisSouth, -1, 3, 0x01, {-1, -1}, 0, 0},
    {11, 1, {153.0f, 0.0f, 83.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {11, 1, {153.0f, 0.0f, 83.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {8, 1, {100.0f, 0.0f, 146.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {70, 31, {-5.2f, 0.0f, -10.7f}, axisWest, 254, 1, 0x21, {-1, -1}, 0, 0},
    {71, 31, {5.2f, 0.0f, -10.7f}, axisEast, 255, 1, 0x21, {-1, -1}, 0, 0},
    {72, 31, {5.4f, 0.0f, -12.0f}, axisSouth, -1, 0, 0x21, {-1, -1}, 0, 0},
    {73, 31, {-5.6f, 0.0f, -12.3f}, axisSouth, -1, 0, 0x21, {-1, -1}, 0, 0},
    {76, 32, {0.0f, 0.0f, -6.6f}, axisSouth, -1, 0, 0x21, {-1, -1}, 0, 0},
    {-1, -1, {0.0f, 0.0f, 0.0f}, axisNorth, -1, 0, 0x23, {-1, -1}, 182, 182},
    {-1, -1, {0.0f, 0.0f, 0.0f}, axisNorth, -1, 0, 0x23, {-1, -1}, 183, 183},
    {12, 1, {227.0f, 0.0f, 47.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {62, 27, {-3.3f, 0.0f, -1.1f}, axisEast, 264, 2, 0x23, {8, -1}, 170, 168},
    {63, 27, {3.0f, 0.0f, -1.0f}, axisWest, 265, 2, 0x23, {8, -1}, 170, 168},
    {64, 28, {1.5f, 0.0f, -1.0f}, axisNorth, 267, 2, 0x23, {10, -1}, 170, 168},
    {65, 29, {-2.2f, 0.0f, -1.0f}, axisNorth, 266, 2, 0x23, {-1, -1}, 0, 0},
    {77, 32, {-3.3f, 0.0f, -5.1f}, axisWest, -1, 3, 0x21, {-1, -1}, 0, 0},
    {78, 32, {3.3f, 0.0f, -5.1f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {66, 30, {0.0f, 0.0f, -1.0f}, axisNorth, 270, 2, 0x23, {9, -1}, 170, 168},
    {74, 31, {0.0f, 0.0f, -4.4f}, axisSouth, -1, 3, 0x21, {-1, -1}, 0, 0},
    {74, 31, {0.0f, 0.0f, -4.4f}, axisSouth, -1, 3, 0x21, {-1, -1}, 0, 0},
    {-1, -1, {0.0f, 0.0f, -1.0f}, axisNorth, -1, 0, 0x23, {-1, -1}, 176, 176},
    {-1, -1, {0.0f, 0.0f, -1.0f}, axisNorth, -1, 0, 0x23, {-1, -1}, 177, 177},
    {13, 1, {101.3f, 0.0f, 47.8f}, axisSouth, -1, 0, 0x00, {-1, -1}, 0, 0},
    {14, 1, {74.2f, 0.0f, 61.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {15, 1, {111.7f, 0.0f, 91.6f}, axisSouth, -1, 0, 0x01, {-1, -1}, 0, 0},
    {16, 1, {141.5f, 0.0f, 88.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {86, 19, {-0.7f, 0.0f, -1.5f}, axisNorth, 213, 2, 0x03, {27, 3}, 175, 168},
    {85, 18, {1.1f, 0.0f, -0.8f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {-1, -1, {1.1f, 0.0f, -0.8f}, axisWest, -1, 0, 0x01, {-1, -1}, 178, 178},
    {17, 1, {121.4f, 0.0f, 218.0f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {18, 1, {157.8f, 0.0f, 220.6f}, axisSouth, -1, 0, 0x01, {-1, -1}, 0, 0},
    {19, 1, {162.8f, 0.0f, 227.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {92, 44, {-0.5f, 0.0f, -6.75f}, axisNorth, -1, 0, 0x00, {2, -1}, 184, 187},
    {91, 43, {-0.6f, 0.0f, -3.7f}, axisSouth, -1, 0, 0x00, {-1, -1}, 0, 0},
    {20, 1, {142.3f, 0.0f, 130.0f}, axisEast, -1, 0, 0x01, {-1, -1}, 0, 0},
    {98, 22, {-2.0f, 0.0f, -0.7f}, axisEast, -1, 0, 0x00, {-1, -1}, 0, 0},
    {97, 21, {-1.0f, 0.0f, -1.0f}, axisNorth, 219, 1, 0x03, {24, 25}, 170, 168},
    {103, 25, {0.0f, 0.0f, -9.0f}, axisNorth, -1, 3, 0x01, {-1, -1}, 0, 0},
    {95, 20, {-2.1f, 0.0f, -4.5f}, axisSouth, -1, 0, 0x01, {-1, -1}, 0, 0},
    {94, 20, {3.7f, 0.0f, -1.0f}, axisWest, -1, 0, 0x00, {-1, -1}, 0, 0},
    {101, 25, {-1.8f, 0.0f, -4.7f}, axisEast, 237, 1, 0x01, {-1, -1}, 0, 0},
    {102, 25, {1.8f, 0.0f, -4.7f}, axisWest, 244, 2, 0x01, {-1, -1}, 0, 0},
    {99, 23, {1.6f, 0.0f, -4.9f}, axisWest, 247, 2, 0x03, {4, -1}, 170, 168},
    {100, 24, {-1.5f, 0.0f, -4.6f}, axisEast, 248, 1, 0x03, {26, -1}, 170, 168},
    {96, 20, {3.7f, 0.0f, -4.7f}, axisSouth, -1, 3, 0x01, {-1, -1}, 0, 0},
    {21, 1, {280.15f, 20.5f, 210.34f}, axisWest, -1, 0, 0x01, {-1, -1}, 0, 0},
    {22, 1, {278.6f, 0.0f, 119.0f}, axisSouth, -1, 0, 0x01, {-1, -1}, 0, 0},
    {25, 1, {268.7f, 0.0f, 210.5f}, axisNorth, -1, 3, 0x01, {-1, -1}, 0, 0},
};
