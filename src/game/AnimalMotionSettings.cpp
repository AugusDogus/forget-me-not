#include "game/AnimalMotionData.h"
#if !defined(__MWERKS__)
#include <limits>
#endif

extern const AnimalMotion::TurnTable turnWeights = {{10, 10, 30, 30, 20}};
extern const AnimalMotion::TurnTable turnAngles = {{60, 196, 120, 136, 180}};
extern const AnimalMotion::DistanceTable distanceWeights = {{30, 30, 40}};

// Animals on another map are outside the search radius.
#if defined(__MWERKS__)
extern const f32 otherMapDistance = 1.0f / 0.0f;
#else
extern const f32 otherMapDistance = std::numeric_limits<f32>::infinity();
#endif

extern const u8 affectionTypes[4] = {10, 18, 0};
extern const u8 affectionLevels[5] = {20, 40, 60, 80, 90};

namespace Wildlife {
struct ResidentPair {
    s32 outer, inner;
};
} // namespace Wildlife

extern const Wildlife::ResidentPair noResidentTargets = {-1, -1};

extern const u32 petIntervalMin = 12;
extern const u32 petIntervalMax = 24;
extern const u32 walkingIntervalMin = 12;
extern const u32 walkingIntervalMax = 24;

// Walking actor 39 uses the shorter interaction range.
extern const f32 actor39Range = 4.0f;
extern const f32 walkingRange = 5.0f;
