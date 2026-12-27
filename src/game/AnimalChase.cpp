#include "game/AnimalMotionData.h"
#include "game/AnimalMovement.h"
#include "game/Point2.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/SaveGame.h"
#endif

namespace AnimalMotion {
extern "C" {
#ifndef AWL_HOST
extern Save* gSaveGame;
#endif

static inline void Copy(Vec& to, const Vec& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

static inline s32 Roll(const s32& minimum, const s32& maximum) {
    s32 low = minimum;
    return low + NextRandom() % (maximum - low + 1);
}

#ifdef AWL_HOST
CompanionData* GetSheepOrGoatRecordByIndex(AnimalData*, s32, u32);
#else
Companion* GetSheepOrGoatRecordByIndex(void*, s32, u32);
#endif

static inline int TurnDegrees(s32 angle) {
    return angle / 10;
}

void ChooseAnimalChaseTarget(AnimalMovement* self, s32 id, s32 room, const Vec* position, s32 threshold) {
#ifdef AWL_HOST
    s32 priority = threshold;
    SaveGame* save = gSaveGame;
    Vec target = save->positions[id];
    CompanionData* best = NULL;
    for (u32 i = 0; i < 8; ++i) {
        CompanionData* candidate = GetSheepOrGoatRecordByIndex(&save->animals, 24, i);
        if (!candidate) break;
        if (priority < candidate->stat128.value &&
            PSVECSquareDistance(position, &save->positions[candidate->id]) <= 6.25f) {
            priority = candidate->stat128.value;
            best = candidate;
        }
    }
#else
    Companion* candidate;
    s32 priority = threshold;
    Save* save = gSaveGame;
    Vec target = *save->Position(id);
    Companion* best = NULL;
    for (s32 i = 0; static_cast<u32>(i) < 8; ++i) {
        candidate = GetSheepOrGoatRecordByIndex(save->animals, 24, i);
        if (candidate == NULL) {
            break;
        }
        if (priority < candidate->priority &&
            PSVECSquareDistance(position, &save->positions[candidate->id]) <= 6.25f) {
            priority = candidate->priority;
            best = candidate;
        }
    }
#endif

    Mtx rotation;
    Vec direction, otherDirection, otherPosition;
    TurnTable weights = turnWeights;
    TurnTable angles = turnAngles;
    PSVECSubtract(&target, position, &direction);
    PSVECNormalize(&direction, &direction);
    if (best != NULL) {
        Copy(otherPosition, save->positions[best->id]);
        PSVECSubtract(&target, &otherPosition, &otherDirection);
        PSVECNormalize(&otherDirection, &otherDirection);
        f32 dot = PSVECDotProduct(&direction, &otherDirection);
        Point2 other, here, path;
        {
            Point2 projected = {otherPosition.z, otherPosition.x};
            other = projected;
        }
        {
            Point2 projected = {position->z, position->x};
            here = projected;
        }
        {
            Point2 projected = {target.z - position->z, target.x - position->x};
            path = projected;
        }
        // Retail checks 0.8660254 first, leaving both lower thresholds unreachable.
        if (ClassifyDirectionSide2D(&other, &here, &path) == 0) {
            if (!(dot < 0.8660254f)) {
                if (dot < 0.0f) {
                    weights.values[1] += 15;
                } else if (dot < -0.8660254f) {
                    weights.values[3] += 20;
                } else {
                    weights.values[4] += 80;
                }
            }
        } else {
            if (!(dot < 0.8660254f)) {
                if (dot < 0.0f) {
                    weights.values[0] += 15;
                } else if (dot < -0.8660254f) {
                    weights.values[2] += 20;
                } else {
                    weights.values[4] += 80;
                }
            }
        }
    }

    s32 turn = Roll(animalTurnMin, animalTurnMax);
    PSMTXRotRad(rotation, 'y',
                0.017453292f *
                    (angles.values[ChooseWeighted(weights.values, 5)] + TurnDegrees(turn)));
    PSMTXMultVec(rotation, &direction, &self->direction);
    DistanceTable distances = distanceWeights;
    PSVECScale(&self->direction, &self->target.position, ChooseWeighted(distances.values, 3) + 1);
    PSVECAdd(&self->target.position, position, &self->target.position);
    self->room = room;
    Copy(self->position, *position);
    self->arrived = false;
    self->mode = 22;
}
}
} // namespace AnimalMotion
