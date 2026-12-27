#ifndef GAME_ANIMAL_MOVEMENT_H
#define GAME_ANIMAL_MOVEMENT_H

#include "game/Directions.h"
#include "game/SaveEntry.h"

struct MapObjectBase;

struct AnimalMovement : SaveEntry {
    struct Target {
        Vec position;
        explicit Target(const Vec& point) : position(point) {}
    };

    Target target;
    f32 speed;
    MapObjectBase* object;
    s32 mode;
    s32 targetId;
    // Cumulative turn weights. Distances are in tenths of a world unit.
    u8 weights[4];
    u8 minDistance;
    u8 maxDistance;
    s8 stall;
    Vec position;
    Vec direction;
    s32 room;
    bool arrived;

    AnimalMovement()
        : target(origin), speed(0.1f), object(NULL), mode(24), targetId(-1), stall(-1),
          position(origin), direction(unitZ), arrived(true) {}

    virtual ~AnimalMovement() {}
    virtual void Serialize(void*);
    s32 Mode() const { return mode; }
};

extern "C" {
void ResetAnimalMovement(AnimalMovement*);
void SetAnimalMovementObject(AnimalMovement*, MapObjectBase* object);
void SetAnimalPointTarget(AnimalMovement*, const Vec* target, s32 room, const Vec* position);
void SetAnimalGroupTarget(AnimalMovement*, const Vec* target, s32 room, const Vec* position);
void SetAnimalFollowTarget(AnimalMovement*, s32 mode, s32 targetId, s32 room, const Vec* position);
void SetAnimalTargetOnModeChange(AnimalMovement*, s32 mode, const Vec* target, s32 room,
                                 const Vec* position, s8 stall);
void SetAnimalPresetDestination(AnimalMovement*, s32 mode, s32 room, const Vec* position, s8 stall);
void ChooseAnimalWanderTarget(AnimalMovement*, s32 room, const Vec* position, const Vec* direction);
void ChooseAlternateAnimalWanderTarget(AnimalMovement*, s32 room, const Vec* position, const Vec* direction);
void ChooseAnimalChaseTarget(AnimalMovement*, s32 id, s32 room, const Vec* position, s32 threshold);
bool IsAnimalStepBlockedByCameraRegion(AnimalMovement*, const Vec* next);
bool CheckAnimalWanderBounds(AnimalMovement*, const Vec* here, const Vec* there);
bool AdvanceAnimalMovement(AnimalMovement*, bool checkArea);
void RedirectAnimalToFarm(AnimalMovement*);
bool TryAnimalMovementPlan(AnimalMovement*, const AnimalMovement* previous);
f32 GetAnimalTargetDistanceSquared(const AnimalMovement* movement);
void ConfigureAnimalWandering(AnimalMovement* movement, u8 straight, u8 turn60, u8 turn120,
                              u8 reverse, f32 minDistance, f32 maxDistance);
}

#endif
