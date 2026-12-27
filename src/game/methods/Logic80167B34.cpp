#include "game/VectorMath.h"
#include "game/Location.h"
#include "game/MapWorld.h"

#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/SaveGame.h"
typedef MotionPose MotionPath;
typedef MotionActor WalkingActor;
#else
struct MotionPath {
    s32 room;
    Vec position;
    Vec direction;
    u8 pad1C[0x28];
    s32 heading;
    u8 pad48[8];
    s32 trackedId;

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }
};

struct WalkingActor {
    u8 pad00[0xBC];
    s32 id;
    u8 padC0[0x3C];
    MotionPath pose;
    u8 pad150[12];
    u8 level;
    u8 pad15D[0x14];
    u8 flag;
    u8 pad172[10];
    u8 variant;
};

struct MotionData {
    u8 prefix[0x29C78];
    Vec positions[130];
    s32 maps[130];

    const Vec* Position(s32 id) const {
        return &positions[id];
    }
};

#endif

struct Ranges {
    f32 values[3];
};

extern "C" {
void* __memcpy(void*, const void*, u32);
#ifdef AWL_HOST
static const Ranges lbl_80256558 = {{4.0f, 5.0f, 6.0f}};
#else
extern MotionData* gSaveGame;
extern const Ranges lbl_80256558;
#endif
extern const f32 lbl_8034B890;
extern const f32 lbl_8034B894;
s32 FindNearestActorByGroup(MotionPath*, u8*, f32*, s32);
s32 CalculateActorPathHeading(MotionPath*, Vec);
void SelectDogClosePlayerReaction(WalkingActor*);
void BeginDogMotion(WalkingActor*, s32);
u8 SelectDogResidentReaction(WalkingActor*, u8);
void SelectDogAnimalReaction(WalkingActor*, u8);

static inline void Face(MotionPath* path, Vec direction) {
    CopyVector(&path->direction, &direction);
    path->heading = CalculateActorPathHeading(path, direction);
}

#ifdef AWL_HOST
bool CanDogReachTarget(WalkingActor*);
#else
static inline bool CanReach(WalkingActor* self) {
    s32 here = self->pose.room;
    Vec source = self->pose.Position();
    s32 id = self->pose.trackedId;
    MotionData* actors = gSaveGame;
    s32 there = actors->maps[id];
    const Vec* target = actors->Position(id);
    Vec destination = *target;
    if (here != there)
        return false;
    if (here == 1 && (!gMapWorld->InFarm(here, &source) || !gMapWorld->InFarm(there, &destination)))
        return false;
    if (gMapWorld->CameraRegion(there, &destination) != -1)
        return false;
    if (InMap2(gMapWorld, 1, &source) == 1) {
        if (!InMap2(gMapWorld, 1, &destination))
            return false;
    } else if (InMap2(gMapWorld, 1, &destination) == 1) {
        return false;
    }
    return true;
}

#endif

static inline f32 ReachLimit(u8 level) {
    u8 tier = level < 70 ? 0 : (level < 90 ? 1 : 2);
    Ranges limits = lbl_80256558;
    return level < 50 ? 100.0f : limits.values[tier];
}

static inline int DistanceClass(u8 level, f32 distance) {
    f32 limit = ReachLimit(level);
    if (limit < distance)
        return 2;
    if (1.5f >= distance)
        return 0;
    return 1;
}

u8 CheckDogActorReactions(WalkingActor* self) {
    f32 ranges[2];
    __memcpy(&ranges[0], &lbl_8034B890, sizeof(f32));
    __memcpy(&ranges[1], &lbl_8034B894, sizeof(f32));
    if (self->variant == 1)
        return 1;
    if (self->flag == 1)
        return 1;
    f32 distance = 25.0f;
    u8 flags = 0x1B;
    s32 target = FindNearestActorByGroup(&self->pose, &flags, &distance, self->id);
    if (target == -1)
        return 1;
    self->pose.trackedId = target;
    distance = SquareRoot(distance);
    u8 range = self->id != 39;
    Vec current = self->pose.Position();
#ifdef AWL_HOST
    const Vec* point = &gSaveGame->positions[target];
#else
    const Vec* point = gSaveGame->Position(target);
#endif
    Vec destination = *point;
    Vec delta;
    PSVECSubtract(&destination, &current, &delta);
    Vec old;
    Vec previous = self->pose.Direction();
    CopyVector(&old, &previous);
    Face(&self->pose, delta);
    if (target == 0) {
#ifdef AWL_HOST
        if (self->level < 50 || !CanDogReachTarget(self)) {
#else
        if (self->level < 50 || !CanReach(self)) {
#endif
            Face(&self->pose, old);
            return 1;
        }
        switch (DistanceClass(self->level, distance)) {
        case 2:
            break;
        case 0:
            SelectDogClosePlayerReaction(self);
            self->flag = 1;
            return 0;
        case 1:
            BeginDogMotion(self, 26);
            self->flag = 1;
            return 0;
        }
    }
    if (distance <= ranges[range]) {
        if (flags & 1) {
            if (!SelectDogResidentReaction(self, flags))
                return 0;
        } else {
            SelectDogAnimalReaction(self, flags);
        }
        self->flag = 1;
        return 0;
    }
    Face(&self->pose, old);
    return 1;
}
}
