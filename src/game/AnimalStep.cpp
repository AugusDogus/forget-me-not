#include "game/AnimalMotionData.h"
#include "game/AnimalMovement.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif
#if !defined(__MWERKS__)
#include <limits>
#endif

namespace AnimalMotion {
struct Limits {
    f32 near, far;
};

extern "C" {
// A near distance of zero makes the current speed the arrival threshold.
// Only modes 18 and 19 stop when the tracked target is too far away.
#if defined(__MWERKS__)
static const f32 noLimit = 1.0f / 0.0f;
#else
static const f32 noLimit = std::numeric_limits<f32>::infinity();
#endif
extern const Limits arrivalLimits[23] = {
    {1.2f, noLimit}, {2.0f, noLimit}, {1.5f, noLimit}, {4.0f, noLimit},
    {0.0f, noLimit}, {0.0f, noLimit}, {1.0f, noLimit}, {0.5f, noLimit},
    {0.0f, noLimit}, {0.0f, noLimit}, {0.0f, noLimit}, {0.0f, noLimit},
    {2.4f, noLimit}, {2.4f, noLimit}, {0.0f, noLimit}, {0.0f, noLimit},
    {1.5f, noLimit}, {1.0f, noLimit}, {2.0f, 5.0f},    {2.0f, 5.0f},
    {0.0f, noLimit}, {0.0f, noLimit}, {0.0f, noLimit},
};

#ifndef AWL_HOST
extern Save* gSaveGame;
#endif

static inline void Copy(Vec& to, const Vec& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

static inline const Vec& SavedPosition(s32 index) {
#ifdef AWL_HOST
    return gSaveGame->positions[index];
#else
    index = index * sizeof(Vec) + sizeof(gSaveGame->data) + sizeof(gSaveGame->animals);
    return Field<Vec>(gSaveGame, index);
#endif
}

static inline bool Wandering(s32 mode) {
    bool result = false;
    if (mode == 20 || mode == 21) {
        result = true;
    }
    return result;
}

bool AdvanceAnimalMovement(AnimalMovement* self, bool checkArea) {
    if (self->arrived) {
        return false;
    }

    s32 mode = self->mode;
    f32 near = arrivalLimits[mode].near;
    f32 far = arrivalLimits[mode].far;
    if (mode == 12 || mode == 13) {
        f32 dx = self->position.x >= self->target.position.x ? self->position.x - self->target.position.x
                                                             : self->target.position.x - self->position.x;
        f32 dz = self->position.z >= self->target.position.z ? self->position.z - self->target.position.z
                                                             : self->target.position.z - self->position.z;
        near = dx >= dz ? 1.5f : 2.4f;
    }
    const Vec* destination;
    if (mode == 18 || mode == 19) {
        Copy(self->target.position, SavedPosition(self->targetId));
        destination = &self->position;
    } else {
        destination = near != 0.0f ? &self->position : &self->target.position;
    }
    if (near == 0.0f) {
        near = self->speed;
    }

    Vec delta, previous, next, target;
    Copy(next, self->position);
    Copy(target, self->target.position);
    Copy(previous, next);
    PSVECSubtract(&target, &next, &delta);
    delta.y = 0.0f;
    f32 distance = PSVECMag(&delta);
    if (distance <= near) {
        Copy(next, *destination);
        self->arrived = true;
    } else if (distance >= far) {
        self->arrived = true;
    } else {
        PSVECNormalize(&delta, &delta);
        Copy(self->direction, delta);
        PSVECScale(&delta, &delta, self->speed);
        PSVECAdd(&next, &delta, &next);
    }

    if (Wandering(self->mode) && checkArea && !CheckAnimalWanderBounds(self, &self->position, &self->target.position)) {
        self->arrived = true;
        return false;
    }
    if (self->object != NULL) {
        if (IsAnimalStepBlockedByCameraRegion(self, &next)) {
            return false;
        }
        switch (self->mode) {
        case 6:
        case 7:
        case 8:
            Copy(self->position, next);
            self->position.y = gMapWorld->GroundHeight(&self->position);
            break;
        default:
            self->object->Move(&self->position, &previous, &next);
            break;
        }
        if (self->position.x != next.x || self->position.z != next.z) {
            s32 current = self->mode;
            if (Wandering(current)) {
                self->arrived = true;
            } else if (current == 11 && checkArea) {
                RedirectAnimalToFarm(self);
            }
            return false;
        }
        return true;
    }
    Copy(self->position, next);
    self->position.y = gMapWorld->RoomHeight(self->room, &next);
    return false;
}
}
} // namespace AnimalMotion
