#include "game/CharacterProfile.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"

struct LocationList {
    LocationList(const LocationList&);

    virtual ~LocationList() {}

    u32 Count() const;
    s32 Get(u32 index) const;
    const void* data;

    bool HasType4() const;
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

struct LocationScores {
    LocationScores() : count(0) {
        Clear();
    }

    virtual ~LocationScores() {}

    void Clear();
    void Append(const LocationScore&);
    void Sort(bool descending);

    u32 Count() const {
        return count;
    }

    u32 count;
    LocationScore scores[32];
};

struct LocationCandidates : LocationScores {
    virtual ~LocationCandidates() {}

    bool Collect(const LocationList&, ResidentSave*, u32 hour, bool type4);
    s32 Choose();
};

extern "C" {
extern u32 lbl_80346BC0;
extern u32 lbl_80346BC4;
extern u32 lbl_80346BC8;
extern u32 lbl_80346BCC;
ResidentSave* GetResidentSave(Resident*);
}

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

inline bool LocationList::HasType4() const {
    for (u32 i = 0; i < Count(); ++i) {
        if (LocationInfo(Get(i)).Type() == 4) {
            return true;
        }
    }
    return false;
}

inline s32 LocationCandidates::Choose() {
    u32 n = Count();
    if (n != 0) {
        Sort(true);
        for (u32 i = 0; i < n; ++i) {
            LocationScore candidate = scores[i];
            if (candidate.score >= Roll(lbl_80346BC8, lbl_80346BCC)) {
                return candidate.id;
            }
        }
        return scores[0].id;
    }
    return 0;
}

extern "C" s32 ChooseUnscheduledResidentLocation(Resident* self) {
    ResidentSave* save = GetResidentSave(self);
    LocationList list(ResidentLocationTable(self->id).Locations());
    bool prefer = CharacterProfile(self->id).Get(CharacterProfile::Average) <=
                  Roll(lbl_80346BC0, lbl_80346BC4);
    bool hasType4 = list.HasType4();
    const bool type4 = prefer && hasType4;
    u32 hour = gClock->Hour();
    LocationCandidates candidates;
    if (!candidates.Collect(list, save, hour, type4)) {
        candidates.Collect(list, save, hour, !type4);
    }
    return candidates.Choose();
}
