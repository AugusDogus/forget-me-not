#include "dolphin/types.h"
#include "game/Field.h"
#include "game/Directions.h"
#ifdef AWL_HOST
#include "game/ResidentTraits.h"
#include "game/SaveGame.h"
#endif

struct ResourceSelection {
    s32 first;
    s32 second;
};

extern "C" {
s32 FindRecordIndexById(s32);
s32 GetRecordIdByIndex(s32);

s32 SelectRecordById(ResourceSelection** self, s32 id) {
    s32 index = FindRecordIndexById(id);
    ResourceSelection* selection = *self;
    s32 old = selection->second;
    selection->second = index;
    return GetRecordIdByIndex(old);
}
}

struct ResourcePair {
    s16 left;
    s16 right;
    s32 id;
};

extern "C" {
extern const ResourcePair recordPlayerCatalog[12];

s32 FindRecordIndexById(s32 id) {
    for (s32 i = 0; i < 12; ++i) {
        if (id == recordPlayerCatalog[i].id) {
            return i;
        }
    }
    return -1;
}
}

struct ActorIdPair {
    s16 actor;
    s16 id;
};

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

ActorIdPair actorIds[49] = {
    {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6},
    {6, 7}, {7, 8}, {8, 9}, {9, 10}, {10, 11}, {11, 12},
    {12, 13}, {13, 14}, {14, 15}, {15, 16}, {16, 17}, {17, 18},
    {18, 19}, {19, 20}, {20, 21}, {21, 22}, {22, 23}, {23, 24},
    {24, 25}, {25, 26}, {26, 27}, {27, 28}, {28, 29}, {29, 30},
    {30, 31}, {31, 32}, {32, 33}, {33, 34}, {34, 35}, {35, 36},
    {36, 37}, {37, 38}, {38, 39}, {39, 56}, {40, 57}, {41, 58},
    {42, 59}, {43, 60}, {44, 61}, {45, 65}, {46, 62}, {47, 63},
    {48, 64},
};

bool IsHouseholdActor(s32 actor) {
    switch (actor) {
    case 0:
    case 1:
        return true;
    case 2:
    case 3:
    case 4:
#ifdef AWL_HOST
        return actor == gSaveGame->spouse;
#else
        return actor == Field<s32>(gSaveGame, 0x27E54);
#endif
    default:
        return false;
    }
}

s32 FindStaticActorSlot(s32 id, s32 fallback) {
    for (s32 i = 0; i < 49; ++i) {
        if (id == actorIds[i].id) {
            return actorIds[i].actor;
        }
    }
    return fallback;
}

s32 FindStaticActorId(s32 actor, s32 fallback) {
    for (s32 i = 0; i < 49; ++i) {
        if (actor == actorIds[i].actor) {
            return actorIds[i].id;
        }
    }
    return fallback;
}
}

#ifdef AWL_HOST
extern "C" GameTime GetResidentVisitStart(const ScheduleEntry* self, const GameTime& base) {
    GameTime result(base);
    result.AddMinutes(self->visit->startMinute);
    return result;
}

extern "C" GameTime GetResidentVisitEnd(const ScheduleEntry* self, const GameTime& base) {
    GameTime result(base);
    result.AddMinutes(self->visit->endMinute);
    return result;
}

struct LocationList {
    virtual ~LocationList();
    const ResidentLocationData::List* data;
};

extern "C" s32 GetResidentLocationAt(const LocationList* self, s32 index) {
    return self->data->locations[index];
}
#else
struct ScheduleTime {
    u32 ticks;

    virtual ~ScheduleTime() {}

    ScheduleTime& AddMinutes(u32 minutes);
};

struct ScheduleSpan {
    u32 start : 11;
    u32 end : 11;
};

struct ScheduleEntry {
    u32* table;
    ScheduleSpan* span;
};

extern "C" ScheduleTime GetResidentVisitStart(const ScheduleEntry* self, const ScheduleTime& base) {
    return ScheduleTime(base).AddMinutes(self->span->start);
}

extern "C" ScheduleTime GetResidentVisitEnd(const ScheduleEntry* self, const ScheduleTime& base) {
    return ScheduleTime(base).AddMinutes(self->span->end);
}

extern "C" s32 GetResidentLocationAt(const void* self, s32 index) {
    const void* list = Field<const void*>(self, 4);
    return Field<const s16*>(list, 4)[index];
}

#endif

struct MotionTarget {
    enum Type { None, Position, Actor };

    u32* table;
    Type type;
    u8 flags;

    union {
        Vec position;
        s32 actor;
    };
};

extern "C" MotionTarget* CopyMotionTarget(MotionTarget* self, const MotionTarget* other) {
    self->type = other->type;
    self->flags = other->flags;
    switch (other->type) {
    case MotionTarget::Actor:
        self->actor = other->actor;
        break;
    case MotionTarget::Position:
        self->position.x = other->position.x;
        self->position.y = other->position.y;
        self->position.z = other->position.z;
        break;
    }
    return self;
}

extern "C" Vec GetMotionTargetPosition(const MotionTarget* self) {
    return self->type == MotionTarget::Position ? self->position : origin;
}
