#include "game/Directions.h"

// AnimalDirections indexes the cardinal axes from the start of this pool.
extern const s32 lbl_802510C8[26] = {
    3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2, 3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0, 0, 0, 0,
};

const Vec unitZ = {0, 0, 1};
const Vec origin = {0, 0, 0};
const Vec axisUp = {0, 1, 0};
const Vec axisEast = {1, 0, 0};
const Vec axisWest = {-1, 0, 0};
const Vec axisNorth = {0, 0, -1};
const Vec axisSouth = {0, 0, 1};

static const f32 diagonal = 0.70710678f;
const Vec axisNorthEast = {diagonal, 0, -diagonal};
const Vec axisSouthEast = {diagonal, 0, diagonal};
const Vec axisNorthWest = {-diagonal, 0, -diagonal};
const Vec axisSouthWest = {-diagonal, 0, diagonal};
