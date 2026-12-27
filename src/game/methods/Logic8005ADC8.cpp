#include "game/Field.h"
#include "game/IdMapController.h"
#include "game/Location.h"
#include "game/Random.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentRoute.h"
#else
struct MapResource {
    MapResource();

    virtual ~MapResource() {}

    const IdResource* resource;
};

struct MapSelection : MapResource {
    MapSelection(u32 index);

    virtual ~MapSelection() {}

    s32 map;
    s32 Select(s32 location, const IdHistory*) const;
    const PathNode* NodeAt(u32) const;
};

extern "C" {
void BindRouteMapData(MapResource*, const IdResource*);
void SetRouteMap(MapSelection*, s32);
u32 FindRoutePointOffset(const MapSelection*, u32);
Vec GetRoutePointPosition(const PathNode*);
}

inline MapSelection::MapSelection(u32 index) : map(0) {
    SetRouteMap(this, index);
}

inline MapResource::MapResource() : resource(NULL) {
    BindRouteMapData(this, NULL);
}
#endif

struct TravelProfile {
    explicit TravelProfile(s32 id);

    virtual ~TravelProfile() {}

    u32 WeatherScore() const;
    u32 ScheduleScore() const;

    s32 id;
    const u8* data;
};

struct LocationList {
    LocationList(const LocationList&);

    virtual ~LocationList() {}

    u32 Count() const;
    s32 Get(u32 index) const;
    const void* data;
};

struct ResidentLocationTable {
    explicit ResidentLocationTable(s32 id);

    virtual ~ResidentLocationTable() {}

    LocationList Locations() const;
    const void* primary;
    const void* locations;
};

struct LocationInfo {
    explicit LocationInfo(s32 id);

    virtual ~LocationInfo() {}

    s32 Type() const;
    s32 Category() const;
    const void* data;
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

#ifndef AWL_HOST
struct TravelActors {
    RoomActors actors;
    u8 field88[0x100 - 0x88];
    IdHistory history;
};
#endif

extern "C" {
extern u32 lbl_80346BF0;
extern u32 lbl_80346BF4;
extern u32 lbl_80346BF8;
extern u32 lbl_80346BFC;
extern u32 lbl_80346C00;
extern u32 lbl_80346C04;
extern u32 lbl_80346C08;
extern u32 lbl_80346C0C;
extern u32 lbl_80346C10;
extern u32 lbl_80346C14;
ResidentSave* GetResidentSave(Resident*);
bool HasResidentLocation(ResidentSave*, s32);
u32 GetResidentLocationScore(ResidentSave*, s32);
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

static inline s32 CurrentRoom(const Resident* self) {
    return self->room;
}

extern "C" s32 ChooseNearbyResidentMapLocation(Resident* self) {
    ResidentSave* save = GetResidentSave(self);
#ifdef AWL_HOST
    const Vec position = self->position;
    Vec heading = self->direction;
#else
    const Vec position = Field<Vec>(self, 0x4C);
    Vec heading = Field<Vec>(self, 0x58);
#endif
    s32 room = CurrentRoom(self);
    LocationList list(ResidentLocationTable(self->id).Locations());
#ifdef AWL_HOST
    IdMapController selection = {};
    SetRouteMap(&selection, MapForRoom(room, &position));
    if (!selection.resource) return 0;
#else
    MapSelection selection(MapForRoom(room, &position));
    TravelActors* actors = &Field<TravelActors>(roomActors, 0);
#endif
    NearbyCandidates candidates;
    for (u32 i = 0; i < list.Count(); ++i) {
        s32 location = list.Get(i);
        if (!LocationAvailable(location) || HasResidentLocation(save, location)) {
            continue;
        }
#ifdef AWL_HOST
        u32 key = selection.Select(location, &AwlResidentMapHistory());
#else
        u32 key = selection.Select(location, &actors->history);
#endif
        if (key == 0xFFFFFFFF) {
            continue;
        }
#ifdef AWL_HOST
        const u32 offset = FindRoutePointOffset(&selection, key);
        if (offset >= selection.resource->nodeCount * sizeof(PathNode)) continue;
        Vec point = selection.NodeAt(offset)->Position();
#else
        Vec point = GetRoutePointPosition(selection.NodeAt(FindRoutePointOffset(&selection, key)));
#endif
        if (InFront(room, point, room, position, heading, 100.0f) && candidates.count < 16) {
            candidates.Append(LocationScore(location, GetResidentLocationScore(save, location)));
        }
    }
    u32 level;
    s32 result = candidates.Choose();
    if (result != 0) {
        u32 score = GetResidentLocationScore(save, result);
#ifdef AWL_HOST
        u32 scale = save->mood;
        level = save->energy / 1000;
#else
        u32 scale = Field<u8>(save, 7);
        level = Field<u32>(save, 8) / 1000;
#endif
        if (LocationInfo(result).Type() != 4) {
            if (score < NextRandom() % (lbl_80346BF8 + 1)) {
                if (scale + score < Roll(lbl_80346BFC, lbl_80346C00)) {
                    result = 0;
                }
                if (level >= scale) {
                    result = 0;
                }
            } else {
                if (scale < NextRandom() % (lbl_80346C04 + 1)) {
                    result = 0;
                }
                if (level >= score) {
                    result = 0;
                }
            }
        } else {
            u32 profile = TravelProfile(self->id).WeatherScore();
            if (profile + score < NextRandom() % (lbl_80346C08 + 1)) {
                if (scale + score < Roll(lbl_80346C0C, lbl_80346C10)) {
                    result = 0;
                }
                if (level >= scale) {
                    result = 0;
                }
            } else {
                if (scale < NextRandom() % (lbl_80346C14 + 1)) {
                    result = 0;
                }
                if (level >= profile) {
                    result = 0;
                }
            }
        }
    }
    const s32 location = result;
    return location;
}
