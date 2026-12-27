#include "game/AnimalMotionData.h"
#include "game/AnimalMovement.h"
#include "game/Location.h"
#include "game/MapWorld.h"
#include "game/Random.h"

namespace AnimalMotion {
// The preset index and the stall groups address the same array.
// Mode 16 uses the first point in the mode 10 group.
struct DestinationTable {
    s32 modes[23];
    Vec points[24];
    Vec random[6];

    const Vec* Group(s32 start) const { return points + start; }
};

const DestinationTable presets = {
    {3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2,
     3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0},
    {
        {0.0f, 0.0f, -6.0f},    {1.8f, 0.0f, -9.3f},     {5.4f, 0.0f, -2.3f},
        {-8.0f, 0.0f, -16.0f},  {179.7f, 13.0f, 134.1f}, {179.7f, 13.0f, 130.4f},
        {179.3f, 0.0f, 148.2f}, {179.9f, 0.0f, 148.4f},
        // Mode 9, by stall.
        {192.3f, 0.0f, 136.2f}, {193.4f, 0.0f, 137.1f}, {195.0f, 0.0f, 137.4f}, {196.2f, 0.0f, 136.7f},
        {191.2f, 0.0f, 133.6f}, {194.8f, 0.0f, 132.5f}, {193.1f, 0.0f, 132.4f}, {192.1f, 0.0f, 133.2f},
        // Mode 10, by stall.
        {193.1f, 0.0f, 135.5f}, {193.7f, 0.0f, 135.9f}, {194.7f, 0.0f, 136.0f}, {195.3f, 0.0f, 135.5f},
        {195.1f, 0.0f, 134.5f}, {194.4f, 0.0f, 133.8f}, {193.7f, 0.0f, 133.7f}, {193.1f, 0.0f, 134.4f},
    },
    {
        {179.0f, 0.0f, 147.6f}, {179.2f, 0.0f, 147.8f}, {179.0f, 0.0f, 148.2f},
        {179.3f, 0.0f, 147.6f}, {179.6f, 0.0f, 147.7f}, {179.9f, 0.0f, 148.4f},
    }
};

extern "C" {
static inline void Copy(Vec& to, const Vec& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

static inline void CopyPoint(Vec& to, const Vec* points, s32 index) {
    Copy(to, points[index]);
}

void SetAnimalPresetDestination(AnimalMovement* self, s32 mode, s32 room, const Vec* position, s8 stall) {
    const DestinationTable& table = presets;
    if (self->mode != mode) {
        switch (mode) {
        case 9:
            CopyPoint(self->target.position, table.Group(8), stall & 7);
            break;
        case 10:
            CopyPoint(self->target.position, table.Group(16), stall & 7);
            break;
        case 8: {
            u32 index = NextRandom() % (animalTargetIndexMax + 1);
            const Vec* point = table.random;
            point += index;
            Copy(self->target.position, *point);
            break;
        }
        default:
            CopyPoint(self->target.position, table.Group(0), mode);
            break;
        }
        self->mode = mode;
        self->arrived = false;
        self->room = room;
        Copy(self->position, *position);
        self->stall = stall;
    }
}

bool CheckAnimalWanderBounds(AnimalMovement* self, const Vec* here, const Vec* there) {
    if (self->room != 1) {
        return true;
    }
    if (!gMapWorld->InFarm(1, here)) {
        if (156.4f > here->x) {
            self->target.position.x = 162.3f;
            self->target.position.z = 154.1f;
            self->target.position.y = gMapWorld->RoomHeight(self->room, &self->target.position);
        } else {
            self->target.position.x = 193.5f;
            self->target.position.z = 157.0f;
            self->target.position.y = gMapWorld->RoomHeight(self->room, &self->target.position);
        }
        PSVECSubtract(&self->target.position, &self->position, &self->direction);
        PSVECNormalize(&self->direction, &self->direction);
        self->mode = 20;
        self->arrived = false;
        return true;
    }
    if (InMap2(gMapWorld, 1, here) == true) {
        if (!gMapWorld->InFarm(1, there) || !InMap2(gMapWorld, 1, there)) {
            return false;
        }
    } else {
        if (!gMapWorld->InFarm(1, there) || InMap2(gMapWorld, 1, there) == true) {
            return false;
        }
    }
    return true;
}

void ConfigureAnimalWandering(AnimalMovement* self, u8 straight, u8 turn60, u8 turn120,
                              u8 reverse, f32 min, f32 max) {
    self->weights[0] = straight;
    self->weights[1] = turn60 + straight;
    self->weights[2] = turn120 + turn60 + straight;
    self->weights[3] = reverse + turn120 + turn60 + straight;
    min = min < 25.0f ? min : 25.0f;
    max = max < 25.0f ? max : 25.0f;
    self->minDistance = 10.0f * min;
    self->maxDistance = 10.0f * max;
}

static inline s32 Roll(const s32& minimum, const s32& maximum) {
    s32 low = minimum;
    return low + NextRandom() % (maximum - low + 1);
}

void ChooseAnimalWanderTarget(AnimalMovement* self, s32 room, const Vec* position, const Vec* direction) {
    int angle = Roll(animalHeadingMin, animalHeadingMax);
    u8 roll = animalHeadingRollMin + NextRandom() % (animalHeadingRollMax - animalHeadingRollMin + 1);
    if (roll > self->weights[0]) {
        if (roll <= self->weights[1]) {
            angle += (angle & 1) ? 600 : -600;
        } else if (roll <= self->weights[2]) {
            angle += (angle & 1) ? 1200 : -1200;
        } else {
            angle += 1800;
        }
    }
    Mtx rotation;
    Vec offset, target;
    PSMTXRotRad(rotation, 'y', 0.017453292f * (angle / 10.0f));
    PSMTXMultVec(rotation, direction, &offset);
    u8 low = self->minDistance;
    u8 distance = low + NextRandom() % (self->maxDistance - low + 1);
    PSVECScale(&offset, &offset, distance / 10.0f);
    PSVECAdd(&offset, position, &target);
    self->room = room;
    Copy(self->position, *position);
    Copy(self->direction, *direction);
    Copy(self->target.position, target);
    self->arrived = false;
    self->mode = 20;
}

void ChooseAlternateAnimalWanderTarget(AnimalMovement* self, s32 room, const Vec* position, const Vec* direction) {
    AnimalMotion::ChooseAnimalWanderTarget(self, room, position, direction);
    self->mode = 21;
}

}
} // namespace AnimalMotion
