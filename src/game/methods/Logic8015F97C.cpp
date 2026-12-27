#include "game/MapObject.h"
#include "game/Directions.h"

struct ActorPath;
extern "C" {
s32 CalculateActorPathHeading(ActorPath*, Vec);
f64 atan2(f64, f64);
}

static inline void WrapHeading(s32& angle) {
    while (angle < 0)
        angle += 360;
    while (angle >= 360)
        angle -= 360;
}

// The turn calculation keeps a full revolution until the heading is committed.
static inline void WrapTurn(s32& angle) {
    while (angle < 0)
        angle += 360;
    while (angle > 360)
        angle -= 360;
}

static inline void RotateHeading(Vec& direction, s32 angle) {
    Mtx rotation;
    Vec facing;
    PSMTXRotRad(rotation, 'y', 0.017453292f * angle);
    PSMTXMultVec(rotation, &unitZ, &facing);
    direction = facing;
}

struct ActorPath {
    s32 room;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec targetDirection;
    f32 speed;
    bool arrived;
    bool aligned;
    MapObjectBase* object;
    s32 heading;
    s32 targetHeading;
    s32 tracking;
    s32 trackedId;
    bool hidden;

    ~ActorPath();

    void SetTargetDirection(Vec value) {
        targetDirection = value;
        targetHeading = CalculateActorPathHeading(this, value);
    }

    void SetTarget(s32 area, const Vec& point) {
        tracking = 0;
        trackedId = -1;
        targetRoom = area;
        target = point;
    }
};

extern "C" {
void SetActorPathHeading(ActorPath* self, s32 angle) {
    WrapHeading(angle);
    self->heading = angle;
    RotateHeading(self->direction, angle);
}

void SetActorPathTargetHeading(ActorPath* self, s32 angle) {
    WrapHeading(angle);
    self->targetHeading = angle;
    RotateHeading(self->targetDirection, angle);
}

void ResetActorPath(ActorPath* self) {
    self->room = 1;
    self->position = origin;
    self->direction = unitZ;
    self->targetRoom = 1;
    self->target = origin;
    self->targetDirection = unitZ;
    self->speed = 0.1f;
    self->arrived = true;
    self->object = 0;
    self->heading = 0;
    self->targetHeading = 0;
    self->tracking = 0;
    self->trackedId = -1;
}

void SetActorPathTargetByHeading(ActorPath* self, s32 room, s32 angle, f32 distance) {
    Mtx rotation;
    Vec direction, offset, target;
    PSMTXRotRad(rotation, 'y', 0.017453292f * angle);
    PSMTXMultVec(rotation, &unitZ, &direction);
    PSVECNormalize(&direction, &direction);
    PSVECScale(&direction, &offset, distance);
    PSVECAdd(&offset, &self->position, &target);
    self->SetTarget(room, target);
}

void SetActorPathDestination(ActorPath* self, s32 room, const Vec* target) {
    Vec direction;
    PSVECSubtract(target, &self->position, &direction);
    self->SetTargetDirection(direction);
    self->SetTarget(room, *target);
}

bool TurnActorPathTowardTarget(ActorPath* self, u8 step) {
    s32 target, current;
    current = self->heading;
    target = self->targetHeading;
    bool done;
    if (current == target) {
        done = true;
    } else {
        s32 angle;
        if (current < 180)
            angle = target - current;
        else
            angle = target + (360 - current);
        WrapTurn(angle);
        if (angle < 180) {
            for (u32 i = 0; i < step; ++i) {
                if (current == target)
                    break;
                ++current;
            }
        } else {
            for (u32 i = 0; i < step; ++i) {
                if (current == target)
                    break;
                --current;
            }
        }
        WrapTurn(current);
        WrapHeading(current);
        self->heading = current;
        RotateHeading(self->direction, current);
        done = false;
    }
    self->aligned = done;
    return done;
}

bool IsWithinActorPathHorizontalRadius(ActorPath*, Vec from, Vec to, f32 radius) {
    Vec flat = to;
    flat.y = from.y;
    return radius >= PSVECDistance(&from, &flat);
}

bool IsActorPathBearingInRange(ActorPath* self, Vec from, Vec to, s32 minimum, s32 maximum) {
    if (maximum < minimum)
        return false;
    Vec delta;
    PSVECSubtract(&to, &from, &delta);
    s32 angle = CalculateActorPathHeading(self, delta);
    if (minimum > angle)
        return false;
    return maximum >= angle;
}

s32 CalculateActorPathHeading(ActorPath*, Vec direction) {
    f32 radians = atan2(direction.x, direction.z);
    s32 angle = static_cast<s32>(57.29578f * radians);
    WrapHeading(angle);
    return angle;
}
}

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame AreaSave;
#else
struct AnimalRecord {
    s32 kind;
};

struct AnimalData {
    u8 data[0x29C78 - 0x27E60];
};

struct AreaSave {
    u8 data[0x27E60];
    AnimalData animals;
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    AnimalData* Animals() {
        return &animals;
    }
};

#endif

struct ActorGroup {
    s32 first;
    u32 count;
};

extern "C" {
#ifndef AWL_HOST
extern AreaSave* gSaveGame;
AnimalRecord* FindAnimalRecord(AnimalData*, s32);
#endif
s32 GetAnimalKindGroup(s32);

s32 FindNearestActorByGroup(ActorPath* self, u8* mask, f32* radiusSquared, s32 exclude) {
    AnimalData* animals;
    AreaSave* save;
    const ActorGroup* group;
    u32 j;
    u8 i;
    s32 id;
    s32 result;
    u8 groups;
    u8 selected;
    bool found;
    bool excludePair;
#ifndef __MWERKS__
    // Retail writes an unset mask on a miss. Both callers ignore it when the result is -1.
    selected = 0;
#endif
    groups = *mask;
    f32 best = *radiusSquared;
    result = -1;
    found = false;
    excludePair = false;
    save = gSaveGame;
#ifdef AWL_HOST
    animals = &save->animals;
#else
    animals = save->Animals();
#endif
    Vec position = self->position;
    const ActorGroup ranges[5] = {{0, 38}, {39, 4}, {44, 4}, {49, 7}, {57, 7}};
    *mask = 0;
    if (exclude == 39 || exclude == 40)
        excludePair = true;
    for (i = 0; i < 5; ++i, groups >>= 1) {
        if (groups & 1) {
            group = &ranges[i];
            id = group->first;
            for (j = 0; j < group->count; ++j, ++id) {
                if (self->room != save->rooms[id])
                    continue;
                if (excludePair == true) {
                    if (id == 39 || id == 40)
                        continue;
                } else if (id == exclude) {
                    continue;
                }
                switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                    break;
                case 4:
                case 5:
                    if (!FindAnimalRecord(animals, id))
                        continue;
                    break;
                }
                f32 distance = PSVECSquareDistance(&position, &save->positions[id]);
                if (distance < best) {
                    best = distance;
                    result = id;
                    found = true;
                    selected = static_cast<u8>(1u << i);
                }
            }
        }
    }
    *radiusSquared = best;
    AnimalRecord* animal = FindAnimalRecord(animals, result);
    if (animal) {
        s32 kind = animal->kind != 29 ? GetAnimalKindGroup(animal->kind) : 6;
        switch (kind) {
        case 0:
        case 1:
            selected = 8;
            break;
        case 2:
            selected = 64;
            break;
        case 3:
            selected = 32;
            break;
        case 4:
        case 5:
            selected = 2;
            break;
        case 6:
            selected = 16;
            break;
        default:
            selected = 4;
            break;
        }
    }
    *mask = selected;
    if (!found)
        result = -1;
    return result;
}
}
