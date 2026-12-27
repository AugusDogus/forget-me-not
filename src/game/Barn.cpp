#include "game/Barn.h"
#if !defined(__MWERKS__)
#include <limits>
#endif

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
extern "C" const s32* FindAnimalRecord(void*, s32);
#endif

extern const Vec stallPositions[] = {
    {-1.1f, 0.0f, -5.0f},  {1.2f, 0.0f, -5.0f},
    {-1.1f, 0.0f, -9.0f},  {1.2f, 0.0f, -9.0f},
    {-1.1f, 0.0f, -13.0f}, {1.2f, 0.0f, -13.0f},
    {-1.1f, 0.0f, -17.0f}, {1.2f, 0.0f, -17.0f},
};

bool SkipsStallFeed(s32 animal);

void Barn::Assign(u32 slot, s32 animal) {
    stalls[slot].Reset();
    stalls[slot].animal = animal;
    if (!SkipsStallFeed(animal)) {
#ifdef AWL_HOST
        s32 kind = FindAnimalRecord(&gSaveGame->animals, animal)->Kind();
#else
        s32 kind = *FindAnimalRecord(static_cast<u8*>(gSaveGame) + 0x27E60, animal);
#endif
        if (kind >= 24 || kind < 0) {
            stalls[slot].mode = 1;
            stalls[slot].count = 1;
        } else {
            stalls[slot].mode = 0;
            stalls[slot].count = 2;
        }
    }
}

void Barn::Remove(s32 animal) {
    for (s32 i = 0; i < 8; ++i) {
        if (stalls[i].animal == animal) {
            stalls[i].Reset();
            return;
        }
    }
}

bool Barn::Empty(u32 slot) const {
    return (u8)(stalls[slot].animal == -1);
}

s32 Barn::Find(s32 animal) const {
    for (s32 i = 0; i < 8; ++i) {
        if (stalls[i].animal == animal) {
            return i;
        }
    }
    return -1;
}

s32 Barn::Animal(u32 slot) const {
    return stalls[slot].animal;
}

bool Barn::HasSpace(u32 slot) const {
    bool available = false;
    for (s32 i = 0; i < stalls[slot].count; ++i) {
        if (stalls[slot].feed[i] == 0) {
            available = true;
        }
    }
    return available;
}

s32 Barn::Feed(u32 slot, u32 index) const {
    return stalls[slot].feed[index];
}

void Barn::SetFeed(u32 slot, u32 index, s32 value) {
    stalls[slot].feed[index] = value;
}

void Barn::ClearFeed(u32 slot, u32 index) {
    stalls[slot].feed[index] = 0;
}

bool Barn::HasFeed(u32 slot) const {
    for (s32 i = 0; i < stalls[slot].count; ++i) {
        if (stalls[slot].feed[i]) {
            return true;
        }
    }
    return false;
}

bool Barn::HasAnyFeed() const {
    for (u32 i = 0; i < 8; ++i) {
        for (s32 j = 0; j < stalls[i].count; ++j) {
            if (stalls[i].feed[j]) {
                return true;
            }
        }
    }
    return false;
}

s32 Barn::Mode(u32 slot) const {
    return stalls[slot].mode;
}

void Barn::SetEnabled(u32 slot, u8 value) {
    stalls[slot].enabled = value;
}

u8 Barn::Enabled(u32 slot) const {
    return stalls[slot].enabled;
}

const Vec* Barn::Position(u32 slot) const {
    return &stallPositions[slot];
}

s32 Barn::Nearest(const Vec* point) const {
    f32 best = 1.0e10f;
    s32 nearest = -1;
    for (u32 i = 0; i < 8; ++i) {
        f32 distance = PSVECSquareDistance(point, &stallPositions[i]);
        if (best > distance) {
            best = distance;
            nearest = i;
        }
    }
    return nearest;
}

s32 Barn::NearestFed(const Vec* point) const {
#if defined(__MWERKS__)
    f32 best = 1.0f / 0.0f;
#else
    f32 best = std::numeric_limits<f32>::infinity();
#endif
    s32 nearest = -1;
    for (u32 i = 0; i < 8; ++i) {
        if (Empty(i) == true || !HasFeed(i)) {
            continue;
        }
        f32 distance = PSVECSquareDistance(point, Position(i));
        if (best > distance) {
            best = distance;
            nearest = i;
        }
    }
    return nearest;
}

// Reset deliberately leaves count unchanged. Assign sets it for feeding animals.
void Barn::Stall::Reset() {
    animal = -1;
    enabled = 0;
    mode = 3;
    for (u32 i = 0; i < 2; ++i) {
        feed[i] = 0;
    }
}

s32 Barn::DoubleFeedId(u32 slot, u32 index) {
    if (slot >= 8) {
        return -1;
    }
    if (index >= 2) {
        return -1;
    }
    return 224 + slot * 3 + index;
}

s32 Barn::SingleFeedId(u32 slot, u32 index) {
    if (slot >= 8) {
        return -1;
    }
    if (index != 0) {
        return -1;
    }
    return 226 + slot * 3;
}

s32 highStock = 16001;
s32 mediumStock = 8001;
s32 lowStock = 1;

s32 FeedStock::Level() const {
    if (amount >= highStock) {
        return 0;
    }
    if (amount >= mediumStock) {
        return 1;
    }
    s32 level = 3;
    if (amount >= lowStock) {
        level = 2;
    }
    return level;
}

bool SkipsStallFeed(s32 animal) {
    switch (animal) {
    case 66:
    case 67:
    case 68:
        return true;
    }
    return false;
}
