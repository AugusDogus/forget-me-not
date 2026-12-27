#include "dolphin/types.h"
#include "game/RoomActors.h"
#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/Virtual.h"

struct ResidentAction {
    s32 value;
};

extern "C" {
s32 GetLowMoodMovementResponse(const ResidentAction*);
s32 GetNormalMoodMovementResponse(const ResidentAction*);
s32 GetHighMoodMovementResponse(const ResidentAction*);
bool HasResidentMotionData(const ResidentAction*);

s32 GetResidentMovementResponse(const ResidentAction* self, s32 index) {
    if (index != 0) {
        if (index != 1) {
            if (index != 2) {
                return 1;
            }
            return GetHighMoodMovementResponse(self);
        }
        return GetNormalMoodMovementResponse(self);
    }
    return GetLowMoodMovementResponse(self);
}

s32 GetResidentMotionEnergyDelta(const ResidentAction* self) {
    bool empty = !HasResidentMotionData(self);
    if (empty) {
        return 0;
    }
    return (self->value & 31) - 9;
}

s32 GetResidentMotionMoodDelta(const ResidentAction* self) {
    bool empty = !HasResidentMotionData(self);
    if (empty) {
        return 0;
    }
    return ((self->value & 0x3E0) >> 5) - 9;
}

u8 CanMoveDuringResidentMotion(const ResidentAction* self) {
    bool empty = !HasResidentMotionData(self);
    if (empty) {
        return true;
    }
    return ((self->value & 0x10000) >> 16) != 0;
}

u8 UsesChildMotionTimer(const ResidentAction* self) {
    bool empty = !HasResidentMotionData(self);
    if (empty) {
        return false;
    }
    return ((self->value & 0x20000) >> 17) != 0;
}

f32 GetChildMotionStatAmount(const ResidentAction* self) {
    bool empty = !HasResidentMotionData(self);
    if (empty) {
        return 0.0f;
    }
    return ((static_cast<u32>(self->value) >> 21) & 127) / 10.0f;
}
}

static inline bool Occupied(const RoomId& room, s32 exclude) {
    RoomActors* actors = roomActors;
    RoomGroup group(room);
    u32 count = group.Count();
    for (u32 i = 0; i < count; ++i) {
        s32 id = group.Member(i);
        if (id != exclude && !actors->Blocked(id) && actors->InRoom(id, room)) {
            return true;
        }
    }
    return false;
}

static inline bool Occupied(const RoomGroup& group, s32 exclude) {
    RoomActors* actors = roomActors;
    u32 count = group.Count();
    for (u32 i = 0; i < count; ++i) {
        s32 id = group.Member(i);
        if (id != exclude && !actors->Blocked(id) && actors->InGroup(id, group.id)) {
            return true;
        }
    }
    return false;
}

extern "C" {
bool IsLastResidentLeavingHomeRoom(const RoomId& room, s32 current, s32 actor, s32 destination) {
    if (room == current && !Occupied(room, actor)) {
        return room != destination;
    }
    return false;
}

bool IsLastResidentLeavingHomeGroup(const RoomGroup& group, s32 current, s32 actor, s32 destination) {
    if (group.Contains(current) && !Occupied(group, actor)) {
        return !group.Contains(destination);
    }
    return false;
}
}

struct LocationScore {
    LocationScore();

    LocationScore(const LocationScore& other) : id(other.id), score(other.score) {}

    s16 id;
    u16 score;

    static bool Before(const LocationScore& a, const LocationScore& b, bool descending) {
        if (descending) {
            return a.score > b.score;
        }
        return b.score > a.score;
    }

    static void Swap(LocationScore& a, LocationScore& b) {
        LocationScore temp = a;
        a = b;
        b = temp;
    }
};

template <u32 Capacity> struct LocationScores {
    virtual ~LocationScores() {}

    u32 count;
    LocationScore items[Capacity];

    void Sort(u32 start, u32 end, bool descending);
};

template <u32 Capacity> void LocationScores<Capacity>::Sort(u32 start, u32 end, bool descending) {
    u32 length = end - start + 1;
    if (length <= 1) {
        return;
    }
    if (length <= 5) {
        u32 stop = end - 1;
        for (u32 i = start; i <= stop; ++i) {
            LocationScore& a = items[i];
            for (u32 j = i + 1; j <= end; ++j) {
                LocationScore& b = items[j];
                if (LocationScore::Before(b, a, descending)) {
                    LocationScore::Swap(a, b);
                }
            }
        }
        return;
    }

    LocationScore pivot = items[length / 2 + start];
    u32 i = start;
    u32 j = end;
    for (;;) {
        while (LocationScore::Before(items[i], pivot, descending)) {
            ++i;
        }
        while (LocationScore::Before(pivot, items[j], descending)) {
            --j;
        }
        if (i >= j) {
            break;
        }
        LocationScore::Swap(items[i], items[j]);
        ++i;
        --j;
    }
    if (i > start) {
        Sort(start, i - 1, descending);
    }
    if (i < end) {
        Sort(i, end, descending);
    }
}

template struct LocationScores<32>;
template struct LocationScores<16>;

#ifdef AWL_HOST
#include "game/ResidentTask.h"
typedef ResidentTask Class_802A90A8;
#else
struct Class_802A90A8 {
    s32 type;

    virtual ~Class_802A90A8();
    virtual s32 Update(u32 events);
    virtual s32 Finish(u32 events);
    virtual s32 Interrupt(u32 events);
    virtual s32 Event(void* event);

    Resident* resident;
};

inline Class_802A90A8::~Class_802A90A8() {
    Field<Polymorphic<4> >(resident, 0x198).~Polymorphic();
}

#endif

struct Class_802A908C : Class_802A90A8 {
    virtual ~Class_802A908C();
};

Class_802A908C::~Class_802A908C() {}
