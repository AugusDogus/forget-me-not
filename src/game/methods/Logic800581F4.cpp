#include "dolphin/types.h"
#include "game/Field.h"
#include "game/Location.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/SavedPositions.h"
#include "game/Singleton.h"

#ifdef AWL_HOST
#include "game/ProductQueue.h"
#include "game/RuntimeState.h"
typedef ProductQueue QueueData;
#else
struct QueueData {
    u8 field00[8];
    s32 values[40];
    s8 head;
    s8 tail;
};
#endif

extern "C" s32 CountQueuedLivestockProducts(const QueueData* queue) {
    s32 count = 0;
    s32 index = static_cast<u8>(queue->head);
    while (static_cast<s8>(index) != queue->tail) {
        ++count;
        index = (static_cast<s8>(index) + 1) % 40;
        index = static_cast<s8>(index);
    }
    return count;
}

struct TravelProfile {
    explicit TravelProfile(s32 id);

    virtual ~TravelProfile() {}

    u32 WeatherScore() const;
    u32 ScheduleScore() const;

    s32 id;
    const u8* data;
};

struct LocationScore {
    LocationScore();

    LocationScore(const LocationScore& other) : id(other.id), score(other.score) {}

    LocationScore(s32 id, u32 score) : id(id), score(score) {}

    s16 id;
    u16 score;
};

struct NearbyScores {
    NearbyScores() : count(0) {
        Clear();
    }

    virtual ~NearbyScores() {}

    void Clear();
    void Append(const LocationScore&);
    void Sort(bool descending);

    u32 Count() const {
        return count;
    }

    u32 count;
    LocationScore scores[16];
};

struct NearbyCandidates : NearbyScores {
    virtual ~NearbyCandidates() {}

    s32 Choose();
};

#ifdef AWL_HOST
typedef ChildStats ResidentStats;
#else
struct ResidentStats;
#endif

struct ResidentPreference {
    s16 location;
    s8 resident;
    s8 category;

    s32 Other() const {
        return resident;
    }
};

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern const s16 lbl_8024EF3C[54];
extern const ResidentPreference lbl_8024EFA8[8];
extern u32 lbl_80346BD0;
extern u32 lbl_80346BD4;
extern u32 lbl_80346BD8;
extern u32 lbl_80346BDC;
extern u32 lbl_80346BE0;
extern u32 lbl_80346BE4;
extern u32 lbl_80346BE8;
extern u32 lbl_80346BEC;
extern u32 lbl_80346BF0;
extern u32 lbl_80346BF4;
ResidentSave* GetResidentSave(Resident*);
u32 GetResidentLocationScore(ResidentSave*, s32);
u32 ResidentProfileValue(ResidentSave*, s32);
u32 GetChildSkillInterest(const ResidentStats*, s32);
s32 ResolveLocationTargetActor(s32, s32, const Vec*);
}

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

inline s32 NearbyCandidates::Choose() {
    u32 n = Count();
    if (n != 0) {
        Sort(true);
        for (u32 i = 0; i < n; ++i) {
            LocationScore candidate = scores[i];
            if (candidate.score >= Roll(lbl_80346BF0, lbl_80346BF4)) {
                return candidate.id;
            }
        }
        return scores[0].id;
    }
    return 0;
}

static inline bool InFront(s32 targetRoom, Vec target, s32 room, Vec position, Vec heading,
                           f32 distanceSquared) {
    if (targetRoom == room) {
        position.y = 0.0f;
        target.y = 0.0f;
        if (PSVECSquareDistance(&target, &position) < distanceSquared) {
            Vec direction;
            PSVECSubtract(&target, &position, &direction);
            if (0.0f != PSVECMag(&direction)) {
                PSVECNormalize(&direction, &direction);
                return PSVECDotProduct(&direction, &heading) >= 0.0f;
            }
        }
    }
    return false;
}

static inline u32 Interest(const ResidentStats* stats, s32 category) {
    switch (category) {
    case 0:
        return GetChildSkillInterest(stats, 3);
    case 1:
        return GetChildSkillInterest(stats, 4);
    case 2:
        return GetChildSkillInterest(stats, 5);
    case 3:
        return GetChildSkillInterest(stats, 2);
    case 4:
        return GetChildSkillInterest(stats, 1);
    case 5:
        return GetChildSkillInterest(stats, 0);
    default:
        return 0;
    }
}

static inline s32 CurrentRoom(const Resident* self) {
    return self->room;
}

static inline u32 Chance(const u32& limit) {
    return NextRandom() % (limit + 1);
}

extern "C" s32 ChooseResidentActorTargetLocation(Resident* self) {
#ifndef AWL_HOST
    void* state = gRuntimeState;
#endif
    SavedPositions* positions = Singleton<SavedPositions, &gSaveGame>::Instance();
    s32 result = 0;
    ResidentSave* save = GetResidentSave(self);
#ifdef AWL_HOST
    const Vec position = self->position;
    Vec heading = self->direction;
#else
    const Vec position = Field<Vec>(self, 0x4C);
    Vec heading = Field<Vec>(self, 0x58);
#endif
    s32 room = CurrentRoom(self);
    if (self->id == 1) {
#ifdef AWL_HOST
        const ResidentStats* stats = &positions->childStats;
#else
        const ResidentStats* stats = &Field<ResidentStats>(positions, 0x14A68);
#endif
        for (u32 i = 0; i < 8; ++i) {
            const ResidentPreference& choice = lbl_8024EFA8[i];
            s32 other = choice.Other();
            s32 otherRoom = positions->rooms[other];
            if (InFront(otherRoom, positions->positions[other], room, position, heading, 9.0f)) {
                if (Interest(stats, choice.category) >= Roll(lbl_80346BD0, lbl_80346BD4) &&
                    ResidentProfileValue(save, other) >= Roll(lbl_80346BD8, lbl_80346BDC)) {
                    result = choice.location;
                }
            }
        }
    }
    if (!result) {
        NearbyCandidates candidates;
        for (u32 i = 0; i < 54; ++i) {
            s32 location = lbl_8024EF3C[i];
            if (!LocationAvailable(location)) {
                continue;
            }
            s32 other = ResolveLocationTargetActor(location, room, &position);
            if (other == -1) {
                continue;
            }
            s32 otherRoom = positions->rooms[other];
            if (!InFront(otherRoom, positions->positions[other], room, position, heading, 9.0f)) {
                continue;
            }
#ifdef AWL_HOST
            if (other == 0 && (gRuntimeState->field3F0 || save->greeted)) {
#else
            if (other == 0 && (Field<u8>(state, 0x3F0) || Field<u8>(save, 0xD))) {
#endif
                continue;
            }
            if (candidates.count < 16) {
                candidates.Append(LocationScore(location, ResidentProfileValue(save, other)));
            }
        }
        result = candidates.Choose();
        if (result != 0) {
            u32 score = GetResidentLocationScore(save, result);
            u32 profile = TravelProfile(self->id).WeatherScore();
#ifdef AWL_HOST
            u32 scale = save->mood;
            u32 level = save->energy / 1000;
#else
            u32 scale = Field<u8>(save, 7);
            u32 level = Field<u32>(save, 8) / 1000;
#endif
            if (profile + score < Chance(lbl_80346BE0)) {
                if (scale + score < Roll(lbl_80346BE4, lbl_80346BE8)) {
                    result = 0;
                }
                if (level >= scale) {
                    result = 0;
                }
            } else {
                if (scale < Chance(lbl_80346BEC)) {
                    result = 0;
                }
                if (level >= profile) {
                    result = 0;
                }
            }
        }
    }
    return result;
}
